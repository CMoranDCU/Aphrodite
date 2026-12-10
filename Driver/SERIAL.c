#include "Headers/SERIAL.h"

#include "../Assembly/Assembly.h"
#include "../Kernel/Headers/despair_stdargs.h"
#include "../Kernel/Headers/despair_string.h"

#define SERIAL_TICKSPERSECOND   115200
#define SERIAL_DLAB_ON          0b1
#define SERIAL_DLAB_OFF         0b0

#define SERIAL_MODEMCTRL_LOOP   (1 << 4)
#define SERIAL_MODEMCTRL_OUT2   (1 << 3)
#define SERIAL_MODEMCTRL_OUT1   (1 << 2)
#define SERIAL_MODEMCTRL_RTS    (1 << 1)
#define SERIAL_MODEMCTRL_DTR    1

#define SERIAL_PORT_DATAREG         0x00
#define SERIAL_PORT_INTERRUPTREG    0x01

//DLAB must be set for these.
#define SERIAL_PORT_BAUDRATELOWER   0x00
#define SERIAL_PORT_BAUDRATEHIGHER  0x01

#define SERIAL_PORT_INTERRUPTIDENT  0x02

#define SERIAL_PORT_LINECONTROLREG  0x03
#define SERIAL_PORT_LINESTATUSREG   0x05

#define SERIAL_PORT_MODEMCONTROLREG 0x04
#define SERIAL_PORT_MODEMSTATUSREG  0x06

#define SERIAL_PORT_SCRATCHREG      0x07

#define SERIAL_LINESTATUS_EMPTYSEND (1 << 5)

static uint16_t COMNumber = 0;

static void SERIALsetDLAB(uint8_t DLAB)
{
    uint8_t Current = ASM_INB(SERIAL_COM1_PORT + SERIAL_PORT_LINECONTROLREG);

    if(DLAB) Current |= ((DLAB & 0b1) << 7);
    else Current &= 127;
    return;
}

uint8_t SERIALsetPrimaryCOM(uint16_t COM, uint16_t BaudRate, uint8_t BitCount, uint8_t StopBit)
{
    //115200 ticks per second
    //-> BaudRate = 115200 / X
    //-> X = 115200 / BaudRate

    //If not a whole number, it is invalid.
    if(SERIAL_TICKSPERSECOND % BaudRate) return 1;

    uint16_t Divisor = SERIAL_TICKSPERSECOND / BaudRate;

    //Clear interrupts.
    ASM_OUTB((COM + SERIAL_PORT_LINECONTROLREG), 0x00);
    ASM_OUTB((COM + SERIAL_PORT_INTERRUPTREG), 0x00);

    //Writing Baud Rate to registers.
    ASM_OUTB((COM + SERIAL_PORT_BAUDRATELOWER), (uint8_t)(Divisor & 0xFF));
    ASM_OUTB((COM + SERIAL_PORT_BAUDRATEHIGHER), (uint8_t)((Divisor >> 8) & 0xFF));

    //Writing Stop bits and Bit Count, as well as setting DLAB.
    uint8_t LineControl = ((StopBit & 0b1) << 2) | (BitCount & 0b11);
    ASM_OUTB((COM + SERIAL_PORT_LINECONTROLREG), LineControl);

    //Interrupt Enabled, FIFO
    ASM_OUTB((COM + SERIAL_PORT_INTERRUPTIDENT), 0xC7);
    ASM_OUTB((COM + SERIAL_PORT_MODEMCONTROLREG), (SERIAL_MODEMCTRL_OUT2 | SERIAL_MODEMCTRL_OUT1 | SERIAL_MODEMCTRL_RTS | SERIAL_MODEMCTRL_DTR));
    
    COMNumber = COM;
    return 0;
}

//PRINTF SPECIFIC
static void SERIALwriteChar(int8_t Character)
{
    while(!(ASM_INB(COMNumber + SERIAL_PORT_LINESTATUSREG) & SERIAL_LINESTATUS_EMPTYSEND));
    ASM_OUTB((COMNumber + SERIAL_PORT_DATAREG), Character);
    return;
}

static void SERIALwriteString(int8_t* String)
{
    for(size_t x = 0; x < strlen(String); x++)
        SERIALwriteChar(String[x]);

    return;
}

static void changeDirection(int8_t* Instruction, uint32_t Size)
{
	int8_t Arr[32] = { 0 };

	for (uint8_t x = 0; x < Size; x++)
		Arr[x] = *(Instruction + ((Size - 1) - x));

	for (uint8_t x = 0; x < Size; x++)
	{
		int8_t* Ptr = Instruction;
		*(Ptr + x) = Arr[x];
	}

	return;
}

static void SERIALwriteBinary(size_t Value)
{
    uint8_t hasInitial = 0;

    SERIALwriteChar('0');
    SERIALwriteChar('b');

    for(uint8_t x = 31; x > 0; x--)
    {
        //if(!((Value & (1 << x)) >> x) && !hasInitial) continue;
        
        //First set bit.
        //if(!hasInitial) hasInitial = 1;
        SERIALwriteChar((uint8_t)('0' + ((Value & (1 << x)) >> x)));
    }

    SERIALwriteChar((uint8_t)'0' + (Value & 0b1));
    return;
}

static void SERIALwriteHex(size_t Value)
{
    int8_t Buffer[sizeof(Value)] = {0};
    memcpy_s((int8_t*)&Value, Buffer, sizeof(Value));
    changeDirection(Buffer, sizeof(Value));

    SERIALwriteString("0x");
    for(uint8_t x = 0; x < sizeof(Value); x++)
    {
        uint8_t Upper = 0, Lower = 0;
        Upper = (uint8_t)(Buffer[x] & (0b1111 << 4)) >> 4;
        Lower = (uint8_t)(Buffer[x] & 0b1111);

        if(Upper > 9) SERIALwriteChar((Upper - 10 + 'A'));
        else SERIALwriteChar((Upper + '0'));

        if(Lower > 9) SERIALwriteChar((Lower - 10 + 'A'));
        else SERIALwriteChar((Lower + '0'));
    }

    return;
}

static void SERIALwriteDecimal(size_t Value)
{
    int8_t Arr[32] = {0};
    uint8_t x = 0; 

    if((Value / 10) == 0)
    {
        SERIALwriteChar((Value % 10) + '0');
        return;
    }

    for(x = 0; x < 32 && (Value / 10) > 0; x++)
    {
        int8_t Temp = (int8_t)((Value % 10) + '0');
        Arr[x] = Temp;
        Value /= 10;
    }

    Arr[x++] = (int8_t)((Value % 10) + '0');

    changeDirection(Arr, x);
    SERIALwriteString(Arr);
    return;
}

void SERIALprintf(int8_t* String, ...)
{
    //Get string length.
    size_t Length = strlen(String);
 
    va_list List;
    va_start(List, String);

    //Printing text.
    for(size_t x = 0; x < Length; x++)
    {
        if(String[x] != '%')
        {
            SERIALwriteChar(String[x]);
            continue;
        }

        switch(String[x + 1])
        {
            case 'd':
            {
                uint32_t Value = va_arg(List, uint32_t);
                SERIALwriteDecimal((size_t)Value);
                break;
            }

            case 'b':
            {
                uint32_t Value = va_arg(List, uint32_t);
                SERIALwriteBinary((size_t)Value);
                break;
            }

            case 'x':
            {
                uint32_t Value = va_arg(List, uint32_t);
                SERIALwriteHex((size_t)Value);
                break;  
            }

            case 's':
            {
                int8_t* TempString = va_arg(List, int8_t*);
                SERIALwriteString(TempString);
                break;
            }

            default:
            {
                SERIALwriteChar(String[x]);
                continue;
            }
        }

        if((x + 1) < Length) x++;
        continue;
    }    

    va_end(List);
    return;
}