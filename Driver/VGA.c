#include "Headers/VGA.h"
#include "Headers/PCI.h"

#include "../Kernel/Headers/despair_string.h"
#include "../Kernel/Headers/despair_stdargs.h"
#include "../Kernel/Headers/despair_stdint.h"

#define VGA_MEMSTART  0x000B8000
#define VGA_MEMEND    0x000BFFFF
#define VGA_MEMSIZE   VGA_MEMEND - VGA_MEMSTART

#define VGA_DISPLAY   0x0449

#define VGA_PRINTF_ARG_BINARY   0x01
#define VGA_PRINTF_ARG_DECIMAL  0x02
#define VGA_PRINTF_ARG_HEX      0x03

static uint16_t CurrentTextWidth = 0;
static uint16_t CurrentTextHeight = 0;

static uint8_t VGAcontrollerPresent = 0;

uint8_t VGAhasController(uint8_t DisplayMode)
{
    for(uint8_t BusCount = 0; BusCount < PCI_BUS_MAX; BusCount++)
        for(uint8_t DeviceCount = 0; DeviceCount < PCI_DEVICE_MAX; DeviceCount++)
        {
            uint16_t VendorID = PCIcheckVendor(BusCount, DeviceCount);
            if(VendorID == PCI_INVALID_VENDOR) continue;
            
            uint16_t ClassID = PCIcheckClass(BusCount, DeviceCount);
            uint8_t ClassCode = (uint8_t)((ClassID >> 8) & 0xFF);
            uint8_t SubClass = (uint8_t)(ClassID & 0xFF);

            //VGA compatible controller.
            if(ClassCode != 0x03 || SubClass != 0x00) continue;

            VGAcontrollerPresent = 1;
            VGAsetVideoMode(DisplayMode);
            VGAprintf("Valid Vendor for VGA - Bus: %d Device: %d \n", BusCount, DeviceCount);
            return 1;                    
        }

    return 0;
}

void flushBuffer(void)
{
    for(uint8_t x = 0; x < 80; x++)
        for(uint8_t y = 0; y < 25; y++)
        {
            volatile uint16_t* Address = (uint16_t*)(VGA_MEMSTART + ((x) + (80 * y)) * 2);
            *Address = 0x0000;
        }

    return;
}

void VGAsetVideoMode(uint8_t DisplayMode)
{
    if(!VGAcontrollerPresent) return; 

    volatile uint8_t* Address = (uint8_t*)VGA_DISPLAY;
    *Address = DisplayMode; 

    //Flushing to remove anything previous on screen.
    flushBuffer();
    return;
}

static void VGAnewLine(void)
{
    CurrentTextHeight++;
    CurrentTextWidth = 0;
    return;
}

static void VGAwriteString(int8_t* String)
{
    if(CurrentTextHeight == 25){
        CurrentTextHeight = 0;
        CurrentTextWidth = 0;
        flushBuffer();
    } 

    while(*String)
    {
        volatile uint16_t* Address = (uint16_t*)(VGA_MEMSTART + ((CurrentTextWidth) + (80 * CurrentTextHeight)) * 2);
        *Address = (uint16_t)((0x07 << 8) | *String++);
        CurrentTextWidth++;
    }

    return;
}

static void VGAwriteBool(uint8_t Bool)
{
    volatile uint16_t* Address = (uint16_t*)(VGA_MEMSTART + ((CurrentTextWidth) + (80 * CurrentTextHeight)) * 2);
    *Address = (uint16_t)((0x07 << 8) | ((Bool & 1) + '0'));

    if(CurrentTextWidth == 80)
    {
        CurrentTextWidth = 0;
        CurrentTextHeight++;
    }

    if(CurrentTextHeight == 25)
    {
        CurrentTextHeight = 0;
        CurrentTextWidth = 0;
        flushBuffer();
        return;
    }

    return;
}

static void VGAwriteChar(int8_t Character)
{
    volatile uint16_t* Address = (uint16_t*)(VGA_MEMSTART + ((CurrentTextWidth) + (80 * CurrentTextHeight)) * 2);
    *Address = (uint16_t)((0x07 << 8) | (Character));

    CurrentTextWidth++;

    if(CurrentTextWidth == 80)
    {
        CurrentTextWidth = 0;
        CurrentTextHeight++;
    }

    if(CurrentTextHeight == 25)
    {
        CurrentTextHeight = 0;
        CurrentTextWidth = 0;
        flushBuffer();
        return;
    }

    return;
}

static void writeNumber(uint8_t Number)
{
    if(CurrentTextHeight == 25)
    {
        CurrentTextHeight = 0;
        CurrentTextWidth = 0;
        flushBuffer();
        return;
    }

    volatile uint16_t* Address = (uint16_t*)(VGA_MEMSTART + ((CurrentTextWidth) + (80 * CurrentTextHeight)) * 2);
    *Address = (uint16_t)((0x07 << 8) | (Number + '0'));
    CurrentTextWidth++;

    if(CurrentTextWidth == 80)
    {
        CurrentTextWidth = 0;
        CurrentTextHeight++;
    }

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

static void VGAwriteBinary(size_t Value)
{
    uint8_t hasInitial = 0;

    VGAwriteChar('0');
    VGAwriteChar('b');

    for(uint8_t x = 31; x > 0; x--)
    {
        //if(!((Value & (1 << x)) >> x) && !hasInitial) continue;
        
        //First set bit.
        //if(!hasInitial) hasInitial = 1;
        VGAwriteChar((uint8_t)('0' + ((Value & (1 << x)) >> x)));
    }

    VGAwriteChar((uint8_t)'0' + (Value & 0b1));
    return;
}

static void VGAwriteHex(size_t Value)
{
    int8_t Buffer[sizeof(Value)] = {0};
    memcpy_s((int8_t*)&Value, Buffer, sizeof(Value));
    changeDirection(Buffer, sizeof(Value));

    VGAwriteString("0x");
    for(uint8_t x = 0; x < sizeof(Value); x++)
    {
        uint8_t Upper = 0, Lower = 0;
        Upper = (uint8_t)(Buffer[x] & (0b1111 << 4)) >> 4;
        Lower = (uint8_t)(Buffer[x] & 0b1111);

        if(Upper > 9) VGAwriteChar((Upper - 10 + 'A'));
        else VGAwriteChar((Upper + '0'));

        if(Lower > 9) VGAwriteChar((Lower - 10 + 'A'));
        else VGAwriteChar((Lower + '0'));
    }

    return;
}

static void VGAwriteDecimal(size_t Value)
{
    int8_t Arr[32] = {0};
    uint8_t x = 0; 

    if((Value / 10) == 0)
    {
        writeNumber((uint8_t)(Value % 10));

        if(CurrentTextHeight == 25){
            CurrentTextHeight = 0;
            flushBuffer();
        }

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
    VGAwriteString(Arr);
    return;
}

void VGAprintf(int8_t* String, ...)
{
    if(!VGAcontrollerPresent) return;

    //Get string length.
    size_t Length = strlen(String);
 
    va_list List;
    va_start(List, String);

    //Printing text.
    for(size_t x = 0; x < Length; x++)
    {
        if(String[x] == '\n')
        {
            VGAnewLine();
            continue;
        }

        if(String[x] != '%')
        {
            VGAwriteChar(String[x]);
            continue;
        }

        switch(String[x + 1])
        {
            case 'd':
            {
                uint32_t Value = va_arg(List, uint32_t);
                VGAwriteDecimal((size_t)Value);
                break;
            }

            case 'b':
            {
                uint32_t Value = va_arg(List, uint32_t);
                VGAwriteBinary((size_t)Value);
                break;
            }

            case 'x':
            {
                uint32_t Value = va_arg(List, uint32_t);
                VGAwriteHex((size_t)Value);
                break;  
            }

            case 's':
            {
                int8_t* TempString = va_arg(List, int8_t*);
                VGAwriteString(TempString);
                break;
            }

            case 'c':
            {
                size_t Character = va_arg(List, size_t);
                VGAwriteChar((int8_t)Character);
                break;
            }

            default:
            {
                VGAwriteChar(String[x]);
                continue;
            }
        }

        if((x + 1) < Length) x++;
        continue;
    }    

    va_end(List);
    return;
}
