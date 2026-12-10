#include "Headers/PIC.h"
#include "../Assembly/Assembly.h"

#define PIC_MasterCommand   0x20
#define PIC_MasterData      0x21

#define PIC_SlaveCommand    0xA0
#define PIC_SlaveData       0xA1

#define PIC_DisablePIC      0xFF

#define ICW1_ICW4	0x01		/* Indicates that ICW4 will be present */
#define ICW1_SINGLE	0x02		/* Single (cascade) mode */
#define ICW1_INTERVAL4	0x04		/* Call address interval 4 (8) */
#define ICW1_LEVEL	0x08		/* Level triggered (edge) mode */
#define ICW1_INIT	0x10		/* Initialization - required! */
 
#define ICW4_8086	0x01		/* 8086/88 (MCS-80/85) mode */
#define ICW4_AUTO	0x02		/* Auto (normal) EOI */
#define ICW4_BUF_SLAVE	0x08		/* Buffered mode/slave */
#define ICW4_BUF_MASTER	0x0C		/* Buffered mode/master */
#define ICW4_SFNM	0x10		/* Special fully nested (not) */

void PICmaskIRQ(uint8_t IRQLine)
{
    uint16_t Port = 0;

    if(IRQLine & 0xF0)
    {
        Port = PIC_SlaveCommand;
        IRQLine >>= 4;
    } 
    else Port = PIC_MasterCommand;
    
    uint8_t Value = ASM_INB(Port);
    Value |= (1 << Port);

    ASM_OUTB(Port, Value);    
    return;
}

void PICunmaskIRQ(uint8_t IRQLine)
{
    uint16_t Port = 0;

    if(IRQLine & 0xF0)
    {
        Port = PIC_SlaveCommand;
        IRQLine >>= 4;
    } 
    else Port = PIC_MasterCommand;
    
    uint8_t Value = ASM_INB(Port);
    Value &= (0xFF - (1 << Port));

    ASM_OUTB(Port, Value);
    return;
}

void PICmaskAll(void)
{
    uint8_t Value = 0xFF;
    ASM_OUTB(PIC_MasterCommand, Value);
    ASM_OUTB(PIC_SlaveCommand, Value);
    return;
}

void PICunmaskAll(void)
{
    uint8_t Value = 0x00;
    ASM_OUTB(PIC_MasterCommand, Value);
    ASM_OUTB(PIC_SlaveCommand, Value);
    return;
}

void PICdisable(void)
{
    uint8_t Value = PIC_DisablePIC;
    ASM_OUTB(PIC_MasterData, Value);
    ASM_OUTB(PIC_SlaveData, Value);
    return;
}

void PICinit(uint8_t MasterPIC, uint8_t SlavePIC)
{
    uint8_t MasterMask = 0, SlaveMask = 0;
    MasterMask = ASM_INB(PIC_MasterCommand);
    SlaveMask = ASM_INB(PIC_SlaveCommand);
    
    ASM_OUTB(PIC_MasterCommand, ICW1_INIT | ICW1_ICW4);
    ASM_OUTB(PIC_SlaveCommand, ICW1_INIT | ICW1_ICW4);

    ASM_OUTB(PIC_MasterData, MasterPIC);
    ASM_OUTB(PIC_SlaveData, SlavePIC);

    //Reapplying the Masks.
    ASM_OUTB(PIC_MasterCommand, MasterMask);
    ASM_OUTB(PIC_SlaveCommand, SlaveMask);
    return;
}