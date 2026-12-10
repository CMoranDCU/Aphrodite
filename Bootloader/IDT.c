#include "../Kernel/Headers/despair_stdint.h"
#include "../Assembly/Assembly.h"
#include "../Driver/Headers/VGA.h"

#define IDT_LOCATION                0x00000000

#define IDT_GATE_TRAP_DPL           0x00
#define IDT_GATE_TRAP_TYPE          0x0F

#define IDT_FAULT_DIVISIONERR       0x00
#define IDT_FAULT_DEBUG             0x01
#define IDT_FAULT_BOUNDRANGEEXC     0x05
#define IDT_FAULT_INVALIDOPCODE     0x06
#define IDT_FAULT_DEVICEUNAVAIL     0x07
#define IDT_FAULT_INVALIDTSS        0x0A
#define IDT_FAULT_SEGNOTPRESENT     0x0B
#define IDT_FAULT_STACKSEGFAULT     0x0C
#define IDT_FAULT_GENERALPROTECTION 0x0D
#define IDT_FAULT_PAGE              0x0E
#define IDT_FAULT_FPUEXCEPTION      0x10
#define IDT_FAULT_ALIGNMENTCHECK    0x11
#define IDT_FAULT_SIMDEXCEPTION     0x13

#define IDT_ABORT_DOUBLEFAULT       0x08


#define IDT_INTERRUPT_NMI           0x02

typedef struct _IDTDescriptor
{
    uint16_t Offset1;
    uint16_t SegmentSelector;

    uint8_t Reserved;

    uint8_t GateType:4;
    uint8_t Reserved1:1;
    uint8_t DPL:2;
    uint8_t Present:1;

    uint16_t Offset2;
} IDTDescriptor;

static IDTDescriptor IDTEntries[255] = { 0 };


__attribute__ ((interrupt)) void IDTexceptionMemoryOOB(struct _IDTDescriptor* Descriptor, uint32_t ErrorCode)
{

    //IRET required for trap gates.
}

__attribute__((interrupt)) void IDTexceptionDoubleFault(struct _IDTDescriptor* Descriptor, uint32_t ErrorCode)
{  
    asm_regdump Registers;
    ASM_DUMPREG(Registers);

    VGAprintf("DOUBLE FAULT...DUMPING REGISTERS \nEAX: %d \nEBX: %d \nECX: %d \nEDX: %d \n", Registers[0], Registers[1], Registers[2], Registers[3]);

    while(1);
    return;
}


void initIDT(void)
{
    IDTDescriptor* DoubleFault = IDTEntries + IDT_ABORT_DOUBLEFAULT;
    DoubleFault->DPL = IDT_GATE_TRAP_DPL;
    DoubleFault->GateType = IDT_GATE_TRAP_TYPE;
    DoubleFault->Present = 1;

    DoubleFault->Offset1 = (uint16_t)((uint32_t)IDTexceptionDoubleFault & 0xFFFF);
    DoubleFault->Offset2 = (uint16_t)((uint32_t)IDTexceptionDoubleFault >> 16);

    ASM_LIDT((uint32_t)IDTEntries);
    return;
}