#include "Headers/despair_io.h"

#include "../Driver/Headers/PCI.h"
#include "../Driver/Headers/VGA.h"

//Drive related Drivers.
#include "../Driver/Headers/SATA.h"

size_t IOgetDrives(DriveDescriptor* DriveList, size_t MaxDriveCount)
{
    //0 Max Drives => You don't want any.
    if(!MaxDriveCount) return 0;

    size_t DriveCount = 0, AHCICount = 0;

    //Enumerating PCI BUS for Drives.
    for(size_t BusIndex = 0; BusIndex < PCI_BUS_MAX; BusIndex++)
        for(size_t DeviceIndex = 0; DeviceIndex < PCI_DEVICE_MAX; DeviceIndex++)
        {
            uint16_t VendorID = PCIcheckVendor(BusIndex, DeviceIndex);
            if(VendorID == PCI_INVALID_VENDOR) continue;
            
            uint16_t ClassID = PCIcheckClass(BusIndex, DeviceIndex);
            uint8_t ClassCode = (uint8_t)((ClassID >> 8) & 0xFF);
            uint8_t SubClass = (uint8_t)(ClassID & 0xFF);      

            //AHCI Class and Subclass
            if(ClassCode == 0x01 && SubClass == 0x06)
            {
                VGAprintf("Valid Vendor for AHCI - Bus: %d, Device: %d \nRetrieving Drives...\n", BusIndex, DeviceIndex);

                sata_abar ABAR = SATAgetABAR(BusIndex, DeviceIndex);
                if(!ABAR)
                {
                    VGAprintf("Invalid ABAR, continuing..\n");
                    continue;
                }

                size_t Count = SATAgetDriveCount(ABAR);

                for(size_t x = 0; x < Count; x++)
                {
                    sata_drive Drive = SATAgetDrive(ABAR, x);

                    switch(Drive->Signature)
                    {
                        case SATA_SIGNATURE_ATA:
                        {
                            VGAprintf("Found SATA Disk Drive...\n");

                            DriveList[DriveCount].Type = DRIVE_TYPE_SATA_DISK;
                            DriveList[DriveCount].Capabilities = (DRIVE_CAPABILITIES_READ | DRIVE_CAPABILITIES_WRITE);
                            break;
                        }

                        case SATA_SIGNATURE_ATAPI:
                        {
                            VGAprintf("Found SATA CD Drive...\n");
                            DriveList[DriveCount].Type = DRIVE_TYPE_SATA_CD;
                            DriveList[DriveCount].Capabilities = (DRIVE_CAPABILITIES_READ | DRIVE_CAPABILITIES_WRITE);
                            break;
                        }

                        default:
                        {
                            VGAprintf("SATA Drive Unknown Signature, continuing...\n");
                            continue;
                        }
                    }

                    SATAinitDrive(Drive, AHCICount, DriveCount);
                    DriveList[DriveCount++].DriveInformation = (void*)Drive;

                    //Making sure we don't surpass limit.
                    if(MaxDriveCount == DriveCount) return DriveCount;               
                }

                AHCICount++;
            }

            //NVMe Class and Subclass
            if(ClassCode == 0x01 && SubClass == 0x08)
            {
                //TODO: Write deez drivers x
            }
        }

    return DriveCount;
}

size_t IOreadDrive(DriveDescriptor* Drive, void* Buffer, uint32_t SectorLow, uint32_t SectorHigh, size_t SectorCount)
{
    //Checking if reading is allowed on Drive.
    if(!(Drive->Capabilities & DRIVE_CAPABILITIES_READ)) return 0;

    switch(Drive->Type)
    {
        case DRIVE_TYPE_SATA_DISK:
        {
            SATAreadDisk((sata_drive)Drive->DriveInformation, (uint8_t*)Buffer, SectorLow, (uint16_t)SectorHigh, SectorCount);
            return SectorCount;
        }

        case DRIVE_TYPE_SATA_CD:
        {
            
            return 0;
        }

        default: break;
    }

    return 0;
}

size_t IOwriteDrive(DriveDescriptor* Drive, void* Buffer, uint32_t SectorLow, uint32_t SectorHigh, size_t SectorCount)
{
    //Checking if reading is allowed on Drive.
    if(!(Drive->Capabilities & DRIVE_CAPABILITIES_WRITE)) return 0;

    switch(Drive->Type)
    {
        case DRIVE_TYPE_SATA_DISK:
        {
            SATAwriteDisk((sata_drive)Drive->DriveInformation, (uint8_t*)Buffer, SectorLow, (uint16_t)SectorHigh, SectorCount);
            return SectorCount;
        }

        case DRIVE_TYPE_SATA_CD:
        {
            
            return 0;
        }

        default: break;
    }

    return 0;    
}