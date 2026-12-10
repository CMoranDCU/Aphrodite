#include "../Kernel/Headers/despair_stdint.h"
#include "../Driver/Headers/VGA.h"
#include "../Assembly/Assembly.h"

#define PCI_RESERVED        (uint8_t) 0

#define PCI_CONFIG_ADDRESS  (uint16_t) 0xCF8
#define PCI_CONFIG_DATA     (uint16_t) 0xCFC

#define PCI_CLASSOFFSET     (uint8_t) 0x8
#define PCI_HEADEROFFSET    (uint8_t) 0xC

#define PCI_BAROFFSET       (uint8_t) 0x10

static uint32_t PCIreadConfig(uint8_t BusNumber, uint8_t DeviceNumber, uint8_t FunctionNumber, uint8_t RegisterOffset)
{
    //Calculating Address.
    uint32_t Address = ((1 << 31) | (PCI_RESERVED << 24) | ((BusNumber & 0xFF) << 16) | ((DeviceNumber & 0x1F) << 11) | ((FunctionNumber & 0b111) << 8) | (RegisterOffset & 0xFF));

    //Writing to the CONFIG_ADDRESS
    ASM_OUTL(PCI_CONFIG_ADDRESS, Address);

    //Getting Results.
    uint32_t Output = ASM_INL(PCI_CONFIG_DATA);
    return Output;
}

static void PCIwriteConfig(uint8_t BusNumber, uint8_t DeviceNumber, uint8_t FunctionNumber, uint8_t RegisterOffset, uint32_t Value)
{
    uint32_t Address = (uint32_t)((1 << 31) | (PCI_RESERVED << 24) | ((BusNumber & 0xFF) << 16) | ((DeviceNumber & 0x1F) << 11) | ((FunctionNumber & 0b111) << 8) | (RegisterOffset & 0xFF));

    //Writing to the CONFIG_ADDRESS
    ASM_OUTL(PCI_CONFIG_ADDRESS, Address);
    ASM_OUTL(PCI_CONFIG_DATA, Value);
    return;
}

uint16_t PCIcheckDevice(uint8_t BusNumber, uint8_t DeviceNumber)
{
    uint32_t Value = PCIreadConfig(BusNumber, DeviceNumber, 0, 0);
    return (Value & 0xFFFF0000) >> 16;
}

uint16_t PCIcheckVendor(uint8_t BusNumber, uint8_t DeviceNumber)
{
    uint32_t Value = PCIreadConfig(BusNumber, DeviceNumber, 0, 0);
    return (uint16_t)(Value & 0xFFFF);
}

uint16_t PCIcheckClass(uint8_t BusNumber, uint8_t DeviceNumber)
{
    uint32_t Value = PCIreadConfig(BusNumber, DeviceNumber, 0, PCI_CLASSOFFSET);
    return (uint16_t)((Value >> 16) & 0xFFFF);
}

uint8_t PCIcheckPROGIF(uint8_t BusNumber, uint8_t DeviceNumber)
{
    uint32_t Value = PCIreadConfig(BusNumber, DeviceNumber, 0, PCI_CLASSOFFSET);    
    return (uint8_t)((Value >> 8) & 0xFF);
}

uint8_t PCIgetHeaderType(uint8_t BusNumber, uint8_t DeviceNumber)
{
    uint32_t Value = PCIreadConfig(BusNumber, DeviceNumber, 0, PCI_HEADEROFFSET);
    return (uint8_t)((Value >> 16) & 0xF);
}

//COMMAND BUFFER.
uint16_t PCIgetCommandBuffer(uint8_t BusNumber, uint8_t DeviceNumber)
{
    uint32_t Value = PCIreadConfig(BusNumber, DeviceNumber, 0, PCI_CLASSOFFSET);
    return (uint16_t)(Value & 0xFFFF);
}

void PCIwriteCommandBuffer(uint8_t BusNumber, uint8_t DeviceNumber, uint16_t CommandBuffer)
{
    uint32_t Value = PCIreadConfig(BusNumber, DeviceNumber, 0, PCI_CLASSOFFSET);
    Value = (Value & 0xFFFF0000) | CommandBuffer;

    PCIwriteConfig(BusNumber, DeviceNumber, 0, PCI_CLASSOFFSET, Value);
    return;
}

uint32_t PCIgetBAR(uint8_t BusNumber, uint8_t DeviceNumber, uint8_t BARNumber)
{
    //Disabling IO & Memory while accessing BAR.
    uint16_t CommandBuffer = PCIgetCommandBuffer(BusNumber, DeviceNumber);
    CommandBuffer &= (0xFFFF - 0b11);
    PCIwriteCommandBuffer(BusNumber, DeviceNumber, CommandBuffer);

    uint32_t Value = PCIreadConfig(BusNumber, DeviceNumber, 0, PCI_BAROFFSET + BARNumber);

    //Re-enabling afterwards.
    CommandBuffer |= 0b11;
    PCIwriteCommandBuffer(BusNumber, DeviceNumber, CommandBuffer);
    return Value & 0xFFFFFFF0;    
}

void PCIremapBAR(uint8_t BusNumber, uint8_t DeviceNumber, uint8_t BARNumber, uint32_t Address)
{
    uint32_t Value = PCIgetBAR(BusNumber, DeviceNumber, BARNumber);
    if(Address % 0x10) return;

    PCIwriteConfig(BusNumber, DeviceNumber, 0, PCI_BAROFFSET + BARNumber, Address);

    //Re-enable device.
    uint16_t CommandBuffer = PCIgetCommandBuffer(BusNumber, DeviceNumber);
    CommandBuffer |= 0b11;

    PCIwriteCommandBuffer(BusNumber, DeviceNumber, CommandBuffer);
    return;
}