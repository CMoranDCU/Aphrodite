#include "../../Kernel/Headers/despair_stdint.h"

typedef uint8_t* eth_device;

uint16_t ETHgetIOADDR(uint8_t BusNumber, uint8_t DeviceNumber);

eth_device ETHgetDevice(uint8_t BusNumber, uint8_t DeviceNumber);
void ETHremapDevice(uint8_t BusNumber, uint8_t DeviceNumber, uint32_t Address);

uint8_t ETHinitDevice(eth_device Device);
uint8_t ETHreadMAC(eth_device Device, uint8_t* Address);