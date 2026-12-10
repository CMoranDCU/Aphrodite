#include "../Kernel/Headers/despair_stdint.h"
#include "../Kernel/Headers/despair_stdio.h"
#include "../Kernel/Headers/despair_stdlib.h"
#include "../Kernel/Headers/despair_string.h"

#include "../Kernel/Headers/despair_io.h"

#include "../Assembly/Assembly.h"

#include "../Driver/Headers/VGA.h"
#include "../Driver/Headers/SERIAL.h"

#include "../Driver/Headers/PCI.h"
#include "../Driver/Headers/SATA.h"
#include "../Driver/Headers/ETH.h"
#include "../Driver/Headers/CMOS.h"
#include "../Driver/Headers/USB.h"

#include "../Driver/Headers/ACPI.h"
#include "../Driver/Headers/PIC.h"

#define GET_BIT(Variable, Index)    (Variable & (1 << Index)) >> Index
#define CLEAR_BIT(Variable, Index)  Variable &= ~(1 << Index)

#define KERNEL_MULTIBOOT

#ifdef KERNEL_BUILD
static eth_device NICDevices[32] = { 0 };
static sata_abar ABARs[32] = { 0 };

#endif 

#ifdef KERNEL_MULTIBOOT
typedef struct _MultibootDescriptor
{
    uint32_t Flags;

    uint32_t MemoryLower;
    uint32_t MemoryUpper;

    uint32_t BootDevice;

    uint32_t CommandLine;
} MultibootDescriptor;

void kernel_start(MultibootDescriptor* MultibootInformation)
#else
void kernel_start(void)
#endif
{
    sata_abar ABAR = 0;
    uint32_t DeviceCount = 0;

    if(!VGAhasController(VGA_TEXTMODE)) return;

    //Assumptions 8)
    //SERIALsetPrimaryCOM(SERIAL_COM1_PORT, 9600, SERIAL_DATABITCOUNT8, SERIAL_STOPBITCOUNT1);
    //SERIALprintf("Hello World! Hex: %x Binary: %b Decimal: %d \n", 0xFF, 0xFF, 0xFF);

    asm_cpuid ID = { 0 };
    ASM_CPUID(ASSEMBLY_CPUIDOP_FEATURES, ID);

    VGAprintf("EAX: %b \nEBX: %b\nECX: %b \nEDX: %b \n", ID[0], ID[1], ID[2], ID[3]);
    VGAprintf("Features; APIC: %d MSRs: %d AES: %d Hypervisor: %d \n", (ID[3] & (0b1 << 9)) >> 9, (ID[3] & (0b1 << 5)) >> 5, (ID[2] & (0b1 << 25)) >> 25, (ID[2] & (0b1 << 31)) >> 31);

    VGAprintf("Maximum Memory: %x \n", MultibootInformation->MemoryUpper * 1024);

    DriveDescriptor Drives[UINT8_MAX] = {0};
    size_t DriveCount = IOgetDrives(Drives, UINT8_MAX);
    VGAprintf("Found %d Drive(s)...\n", DriveCount);

    if(!DriveCount) goto end;

    usb_host Host = USBgetHost();
    USBtrolling(Host);
end:
    while(1);
    return;

    //Getting ACPI Table Location.

/*
    RSDPDescriptor* RSDP = ACPIgetRSDP();
    if(!RSDP) 
    {
        VGAprintf("Failed to find an RSDP\n");
        while(1);
    }

    FADTDescriptor* FADT = ACPIgetFADT(RSDP);
    DSDTDescriptor* DSDT = ACPIgetDSDT(FADT);

    VGAprintf("Size of the AML Code Block: %d \n", (uint32_t)(DSDT->Length - sizeof(DSDTDescriptor) + sizeof(void*)));
    

    MADTDescriptor* MADT = ACPIgetMADT(RSDP);
    if(MADT) VGAprintf("LAPIC: %x \n", MADT->LocalAPICAddress);

    MCFGDescriptor* PCIe = ACPIgetMCFG(RSDP);
    if(PCIe) VGAprintf("Found PCIe at: %x \n", PCIe);

    for(uint8_t Bus = 0; Bus < PCI_BUS_MAX; Bus++)
    {
        for(uint8_t Device = 0; Device < PCI_DEVICE_MAX; Device++)
        {
            uint16_t Vendor = PCIcheckVendor(Bus, Device);
            uint16_t Class = Vendor;

            if(Vendor == PCI_INVALID_VENDOR) continue;
            
            Class = PCIcheckClass(Bus, Device);
            uint8_t ClassCode = (uint8_t)((Class >> 8) & 0xFF);
            uint8_t SubClass = (uint8_t)(Class & 0xFF);           

            //Network Controller Found.
            if(ClassCode == 0x02 && SubClass == 0x00)
            {
                eth_device MMIOAddress = ETHgetDevice(Bus, Device);
                if(!MMIOAddress) continue;

                VGAprintf("Network Card found at: %x \n", (uint32_t*)MMIOAddress);
                
                if(ETHinitDevice(MMIOAddress))
                {
                    VGAprintf("NO EEPROM PRESENT \n");
                    continue;
                } 

                uint8_t MAC[6] = {0};
                ETHreadMAC(MMIOAddress, MAC);
                VGAprintf("MAC Address: %x \n", (uint32_t)*((uint32_t*)MAC));
                DeviceCount++;
                continue;
            }
            
            //AHCI Controller Found.
            if(ClassCode == 0x01 && SubClass == 0x06)
            {
                ABAR = SATAgetABAR(Bus, Device);
                if(!ABAR) continue;

                VGAprintf("AHCI Card found at: %x \n", (uint32_t*)ABAR);

                size_t Count = SATAgetDriveCount(ABAR);
                VGAprintf("Drive Count: %d \n", (uint32_t)Count);
                if(!Count) continue;

                sata_drive Drive = SATAgetDrive(ABAR, Count - 1);
                
                VGAprintf("Setting up the drive.\n");
                SATAinitDrive(Drive, 0);

                int8_t Buffer[512] = {0};
                memset_s(Buffer, 'E', 512);

                SATAwriteDisk(Drive, Buffer, 0, 0, 1);

                int8_t TempBuffer[512] = {0};

                SATAreadDisk(Drive, (uint8_t*)TempBuffer, 0, 0, 1);

                VGAprintf("%d", TempBuffer[0]);
                //Then we can initialise SATAreadDisk/writes.
                DeviceCount++;
                continue;
            }

            if(ClassCode == 0x04 && SubClass == 0x03)
            {
                VGAprintf("Found an Audio controller.\n");
                continue;
            }
        }
    }
*/

    while(1);
    return;
}