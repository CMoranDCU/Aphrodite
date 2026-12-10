#include "Headers/ETH.h"
#include "Headers/PCI.h"
#include "../Kernel/Headers/despair_stdlib.h"
#include "Headers/VGA.h"
#include "Headers/CMOS.h"

#define ETH_BARADDRESS      0x00

#define ETH_REGISTER_CTRL1      0x0000
#define ETH_REGISTER_CTRL2      0x0004

#define ETH_REGISTER_STAT1      0x0008
#define ETH_REGISTER_STAT2      0x000C

#define ETH_REGISTER_EEPROM     0x0010
#define ETH_REGISTER_EEREAD     0x0014

#define ETH_REGISTER_CTRL3      0x0018

#define ETH_CONTROL_VALUE       0b100111
#define ETH_EEPROM_ACCESS_TRUE  0b1
#define ETH_EEPROM_ACCESS_FALSE 0b0

#define ETH_EEPROM_MAC1         0x00
#define ETH_EEPROM_MAC2         0x01
#define ETH_EEPROM_MAC3         0x02

#define ETH_EEPROM_COMPAT       0x03

#define ETH_EEPROM_IMGVER       0x05

#define ETH_EEPROM_INITCTRL1    0x0A
#define ETH_EEPROM_INITCTRL2    0x0F

#define ETH_EEPROM_DEVICEID     0x0D
#define ETH_EEPROM_VENDORID     0x0E

#define ETH_EEPROM_IPV4ADDR1    0x15
#define ETH_EEPROM_IPV4ADDR2    0x16

#define ETH_EEPROM_IPV6ADDR1    0x17
#define ETH_EEPROM_IPV6ADDR2    0x18
#define ETH_EEPROM_IPV6ADDR3    0x19
#define ETH_EEPROM_IPV6ADDR4    0x1A
#define ETH_EEPROM_IPV6ADDR5    0x1B
#define ETH_EEPROM_IPV6ADDR6    0x1C
#define ETH_EEPROM_IPV6ADDR7    0x1D
#define ETH_EEPROM_IPV6ADDR8    0x1E

static uint32_t ETHvalidDevice(uint8_t BusNumber, uint8_t DeviceNumber)
{
    uint32_t MMIOAddress = PCIgetBAR(BusNumber, DeviceNumber, ETH_BARADDRESS);
    if(MMIOAddress && !(MMIOAddress & 0b11)) return 1;
    return 0;
}

eth_device ETHgetDevice(uint8_t BusNumber, uint8_t DeviceNumber)
{
    if(!ETHvalidDevice(BusNumber, DeviceNumber)) return NULL;

    eth_device MMIOAddress = (eth_device)PCIgetBAR(BusNumber, DeviceNumber, ETH_BARADDRESS);
    
    //Enable Bus Mastering, Memory IO and stuff.
    uint16_t CommandBuffer = PCIgetCommandBuffer(BusNumber, DeviceNumber);
    CommandBuffer |= 0b111;

    PCIwriteCommandBuffer(BusNumber, DeviceNumber, CommandBuffer);
    return MMIOAddress;
}

void ETHremapDevice(uint8_t BusNumber, uint8_t DeviceNumber, uint32_t Address)
{
    PCIremapBAR(BusNumber, DeviceNumber, ETH_BARADDRESS, Address);

    uint16_t CommandBuffer = PCIgetCommandBuffer(BusNumber, DeviceNumber);
    CommandBuffer |= 0b111;

    PCIwriteCommandBuffer(BusNumber, DeviceNumber, CommandBuffer);
    return;
}

uint16_t ETHgetIOADDR(uint8_t BusNumber, uint8_t DeviceNumber)
{
    //Getting IOAddress BAR.
    for(uint8_t x = 1; x < PCI_BAR_COUNT; x++)
    {
        uint32_t IOAddress = PCIgetBAR(BusNumber, DeviceNumber, x);
        if((IOAddress & 0b1)) return IOAddress; 
    }

    return 0;
}

static void ETHwriteRegister(eth_device Device, uint32_t RegisterOffset, uint32_t Value)
{
    volatile uint32_t* Pointer = (uint32_t*)(Device + RegisterOffset);
    *Pointer = Value;
    return;
}

static void ETHtoggleEEPROMAccess(eth_device Device, uint8_t Toggle)
{
    volatile uint32_t* Pointer = (uint32_t*)(Device + ETH_REGISTER_EEPROM);
    uint32_t Value = ETH_CONTROL_VALUE | ((Toggle & 1) << 6);
    *Pointer = Value;

    if(Toggle) while(!(*Pointer & (1 << 7)));
    return;
}

static uint16_t ETHreadEEPROM(eth_device Device, uint8_t Address)
{
    uint32_t Value = ((Address << 8)) | 1;
    ETHwriteRegister(Device, ETH_REGISTER_EEREAD, Value);

    volatile uint32_t* Pointer = (uint32_t*)(Device + ETH_REGISTER_EEREAD);
    while(!(*Pointer & (1 << 4)));

    return (uint16_t)((*Pointer & (0xFFFF << 16)) >> 16);
}

uint8_t ETHreadMAC(eth_device Device, uint8_t* Address)
{
    uint16_t* Pointer = (uint16_t*)Address;
    ETHtoggleEEPROMAccess(Device, ETH_EEPROM_ACCESS_TRUE);

    Pointer[0] = ETHreadEEPROM(Device, 0x00);
    Pointer[1] = ETHreadEEPROM(Device, 0x01);
    Pointer[2] = ETHreadEEPROM(Device, 0x02);

    ETHtoggleEEPROMAccess(Device, ETH_EEPROM_ACCESS_FALSE);
    return 0;
}

uint8_t ETHinitDevice(eth_device Device)
{
    //Send a reset 
    volatile uint32_t* Pointer = (uint32_t*)(Device + ETH_REGISTER_CTRL1);
    volatile uint32_t Value = *Pointer;
    Value |= (1 << 26);    

    *Pointer = Value;    

    //Small Delay (Stated in spec)
    uint8_t Delay = CMOSgetSecond();
    while(Delay != CMOSgetSecond());

    //Waiting for bit to clear.
    while((*Pointer) & (1 << 26));

    uint32_t EEPROMPresent = (uint32_t)((*((uint32_t*)(Device + ETH_REGISTER_EEPROM)) >> 8) & 1);
    if(!EEPROMPresent) return 1;
    return 0;
} 

uint32_t ETHgetMACAddress(uint32_t MMIOAddress);