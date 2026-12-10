#include "despair_stdint.h"

typedef enum _DriveType
{
    DRIVE_TYPE_SATA_DISK    = 0x01,
    DRIVE_TYPE_SATA_CD      = 0x02,
    
    DRIVE_TYPE_NVME_DISK    = 0x11,
} DriveType;

typedef enum _DriveCapabilities
{
    DRIVE_CAPABILITIES_READ     = 0x01,
    DRIVE_CAPABILITIES_WRITE    = 0x02,
    DRIVE_CAPABILITIES_DMA      = 0x04,
    DRIVE_CAPABILITIES_LBA      = 0x08,
} DriveCapabilities;

typedef volatile struct _DriveDescriptor
{
    uint8_t Type;
    uint8_t Capabilities;

    void* DriveInformation;
} DriveDescriptor;

size_t IOgetDrives(DriveDescriptor* DriveList, size_t MaxDriveCount);

size_t IOreadDrive(DriveDescriptor* Drive, void* Buffer, uint32_t SectorLow, uint32_t SectorHigh, size_t SectorCount);
size_t IOwriteDrive(DriveDescriptor* Drive, void* Buffer, uint32_t SectorLow, uint32_t SectorHigh, size_t SectorCount);

//Video Related

//USB Related.
typedef enum _USBType
{
    USB_TYPE_KEYBOARD   = 0x01,
    USB_TYPE_MOUSE      = 0x02,

    USB_TYPE_STORAGE    = 0x03,
} USBType;

typedef volatile struct _USBDescriptor
{
    uint8_t Type;
} USBDescriptor;