#include "../../Kernel/Headers/despair_stdint.h"

#define PCI_BUS_MAX     UINT8_MAX
#define PCI_DEVICE_MAX  32

#define PCI_BAR_COUNT   6

//Invalid Vendor
#define PCI_INVALID_VENDOR  0xFFFF

//CPUs/GPUs
#define PCI_VENDOR_INTEL    0x8086
#define PCI_VENDOR_AMD      0x1022
#define PCI_VENDOR_NVIDIA   0x10DE

//Supposed Hard Drives
#define PCI_VENDOR_SAMSUNG  0x144D
#define PCI_VENDOR_SEAGATE  0x1BB1
#define PCI_VENDOR_WD       0x1B96
#define PCI_VENDOR_TOSHIBA  0x1179

uint16_t PCIcheckDevice(uint8_t BusNumber, uint8_t DeviceNumber);
uint16_t PCIcheckVendor(uint8_t BusNumber, uint8_t DeviceNumber);
uint16_t PCIcheckClass(uint8_t BusNumber, uint8_t DeviceNumber);
uint8_t PCIcheckPROGIF(uint8_t BusNumber, uint8_t DeviceNumber);

uint8_t PCIgetHeaderType(uint8_t BusNumber, uint8_t DeviceNumber);

uint32_t PCIgetBAR(uint8_t BusNumber, uint8_t DeviceNumber, uint8_t BARNumber);
void PCIremapBAR(uint8_t BusNumber, uint8_t DeviceNumber, uint8_t BARNumber, uint32_t Address);

uint16_t PCIgetCommandBuffer(uint8_t BusNumber, uint8_t DeviceNumber);
void PCIwriteCommandBuffer(uint8_t BusNumber, uint8_t DeviceNumber, uint16_t CommandBuffer);