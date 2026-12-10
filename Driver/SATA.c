#include "Headers/PCI.h"
#include "Headers/SATA.h"
#include "Headers/VGA.h"

#include "../Kernel/Headers/despair_string.h"
#include "../Kernel/Headers/despair_stdlib.h"
#include "../Kernel/Headers/despair_stdbool.h"

//TODO: Study more about Physical Region Descriptors
#define SATA_DISKCLASS      (uint16_t) 0x0106
#define SATA_BARADDRESS     (uint8_t)  0x14

#define SATA_PORT_MAX       (uint8_t)  0x20
#define SATA_DRIVE_PRESENT  (uint8_t)  0x03

#define	SATA_SIGNATURE_ATA		0x00000101	// SATA drive
#define	SATA_SIGNATURE_ATAPI	0xEB140101	// SATAPI drive
#define	SATA_SIGNATURE_SEMB		0xC33C0101	// Enclosure management bridge
#define	SATA_SIGNATURE_PM		0x96690101	// Port multiplier

#define SATA_COMMAND_ATAPI      (1 << 24)

#define SATA_COMMAND_START      (1 << 0)
#define SATA_COMMAND_FISENABLE  (1 << 4)

#define SATA_COMMAND_CMD        (1 << 15)
#define SATA_COMMAND_FIS        (1 << 14)

#define	SATA_AHCI_BASE	        0x300000

#define SATA_COMMANDLIST_ALIGNMENT  1024* 32
#define SATA_RECEIVEDFIS_ALIGNMENT  256 * 32
#define SATA_COMMANDTABLE_ALIGNMENT 256 * 32

#define SATA_PORT_OFFSET (SATA_COMMANDLIST_ALIGNMENT + SATA_RECEIVEDFIS_ALIGNMENT + SATA_COMMANDTABLE_ALIGNMENT)
#define SATA_AHCI_OFFSET SATA_PORT_OFFSET * SATA_PORT_MAX

#define SATA_COMMANDTABLE_LOCATION(AHCIIndex, PortIndex)    SATA_AHCI_BASE + (SATA_AHCI_OFFSET * AHCIIndex) + (SATA_PORT_OFFSET * PortIndex)
#define SATA_COMMANDLIST_LOCATION(AHCIIndex, PortIndex)     SATA_AHCI_BASE + (SATA_AHCI_OFFSET * AHCIIndex) + (SATA_PORT_OFFSET * PortIndex) + SATA_COMMANDLIST_ALIGNMENT
#define SATA_FISLIST_LOCATION(AHCIIndex, PortIndex)         SATA_AHCI_BASE + (SATA_AHCI_OFFSET * AHCIIndex) + (SATA_PORT_OFFSET * PortIndex) + SATA_COMMANDLIST_ALIGNMENT + SATA_RECEIVEDFIS_ALIGNMENT

#define SATA_GHC_AHCI_ENABLE        (1 << 31)
#define SATA_GHC_INTERRUPT_ENABLE   (1 << 1)
#define SATA_GHC_RESET              (1 << 0)

#define SATA_DEV_BUSY 0x80
#define SATA_DEV_DRQ 0x08

typedef enum _FISTypes
{
    FIS_REGISTER_HOST2DEVICE = 0x27,
    FIS_REGISTER_DEVICE2HOST = 0x34,
    FIS_REGISTER_DMAACTIVATE = 0x39,
    FIS_REGISTER_DMASETUP    = 0x41,
    FIS_DATA                 = 0x46,
    FIS_BIST                 = 0x58,
    FIS_PIO_SETUP            = 0x5F,
    FIS_DEVICE_BITS          = 0xA1
} FISTypes;

typedef enum _CommandTypes
{
    COMMANDTYPE_NOP = 0x00,
    COMMANDTYPE_IDENTIFY = 0xEC,

    COMMANDTYPE_PIO_READSECTORS = 0x20,
    COMMANDTYPE_PIO_READLONG = 0x22,
    COMMANDTYPE_DMA_READEXT = 0x25,

    COMMANDTYPE_PIO_WRITESECTORS = 0x30,
    COMMANDTYPE_PIO_WRITELONG = 0x32,
    COMMANDTYPE_DMA_WRITEEXT = 0x35
} CommandTypes;

typedef struct _FISHostToDevice
{
    uint8_t FISType;

    uint8_t PortMultiplier:4;
    uint8_t Reserved1:3;
    uint8_t isCommand:1;

    uint8_t Command;
    uint8_t Feature1;

    uint8_t LBA1;
    uint8_t LBA2;
    uint8_t LBA3;

    uint8_t Device;

    uint8_t LBA4;
    uint8_t LBA5;
    uint8_t LBA6;

    uint8_t Feature2;

    uint8_t Count1;
    uint8_t Count2;

    uint8_t Reserved2;
    uint8_t Control;

    uint8_t Reserved3[4];
} FISHostToDevice;

typedef struct _FISDeviceToHost
{
    uint8_t FISType;

    uint8_t PortMultiplier:4;
    uint8_t Reserved1:2;
    uint8_t isInterrupt:1;
    uint8_t Reserved2:1;

    uint8_t Status;
    uint8_t Error;

    uint8_t LBA1;
    uint8_t LBA2;
    uint8_t LBA3;

    uint8_t Device;

    uint8_t LBA4;
    uint8_t LBA5;
    uint8_t LBA6;

    uint8_t Reserved3;
    
    uint16_t Count;
    uint16_t Reserved4;

    uint32_t Reserved5;

} FISDeviceToHost;

typedef struct _FISData
{
    uint8_t FISType;

    uint8_t PortMultiplier:4;
    uint8_t Reserved1:4;

    uint16_t Reserved2;

    uint32_t* Data;
} FISData;

typedef volatile struct _CommandHeaderDescriptor
{
    uint8_t CommandFISLength:5;
    uint8_t ATAPI:1;
    uint8_t Write:1;
    uint8_t Prefetchable:1;

    uint8_t Reset:1;
    uint8_t BIST:1; 
    uint8_t ClearBusy:1;
    uint8_t Reserved1:1;
    uint8_t PortMultiplier:4;

    uint16_t PhysicalRegionDescriptorEntryCount;

    volatile uint32_t PhysicalRegionDescriptorSize;

    uint32_t CommandTableBaseAddress;
    uint32_t CommandTableBaseAddressUpper;
} CommandHeaderDescriptor;

typedef struct _PhysicalRegionDescriptor
{
    uint32_t DataBaseAddress;
    uint32_t DataBaseAddressUpper;

    uint32_t Reserved1;

    uint32_t DataByteCount:22;
    uint32_t Reserved2:9;
    uint32_t InterruptOnCompletion:1;
} PhysicalRegionDescriptor;

typedef volatile struct _CommandTableDescriptor
{
    int8_t CommandFIS[64];
    uint8_t ATAPICommand[16];

    uint8_t Reserved[48];

    PhysicalRegionDescriptor PhysicalRegionBuffer[1];
} CommandTableDescriptor;

static uint8_t SATAcheckABAR(uint8_t Bus, uint8_t Device)
{
    uint16_t Class = PCIcheckClass(Bus, Device);
    if(Class != SATA_DISKCLASS) return 0;
    return 1;
}

sata_abar SATAgetABAR(uint8_t Bus, uint8_t Device)
{
    if(!SATAcheckABAR(Bus, Device)) return NULL;

    uint16_t CommandBuffer = PCIgetCommandBuffer(Bus, Device);
    CommandBuffer |= 0b11;
    CommandBuffer &= 0xFFFF - (1 << 10);

    PCIwriteCommandBuffer(Bus, Device, CommandBuffer);
    return (sata_abar)PCIgetBAR(Bus, Device, SATA_BARADDRESS);
}

size_t SATAgetDriveCount(sata_abar ABAR)
{
    size_t Count = 0;

    AbarDescriptor* Descriptor = (AbarDescriptor*)ABAR;

    //Reset the ABAR.
    //Descriptor->GlobalHostControl |= SATA_GHC_RESET; 
    //while(Descriptor->GlobalHostControl & SATA_GHC_RESET);

    //Enable AHCI mode and Interrupts.
    Descriptor->GlobalHostControl |= (SATA_GHC_AHCI_ENABLE | SATA_GHC_INTERRUPT_ENABLE);

    while(!(Descriptor->GlobalHostControl & SATA_GHC_AHCI_ENABLE));

    for(uint8_t x = 0; x < SATA_PORT_MAX; x++)
    {
        size_t Value = 1 << x;

        if(!(Descriptor->ImplementedPorts & Value)) continue;
        
        uint8_t isActive = (Descriptor->Ports[x].SATAStatus >> 8) & 0xF;
        if(!isActive) continue;    

        //Port is implemented and is Active. -> Get Type.
        if(Descriptor->Ports[x].Signature == SATA_SIGNATURE_ATA) Count++;
        continue;
    }

    return Count;
}

sata_drive SATAgetDrive(sata_abar ABAR, uint8_t Index)
{
    AbarDescriptor* Descriptor = (AbarDescriptor*)ABAR;
    size_t Count = 0;

    for(uint8_t x = 0; x < SATA_PORT_MAX; x++)
    {
        size_t Value = 1 << x;

        if(!(Descriptor->ImplementedPorts & Value)) continue;
        
        uint8_t isActive = (Descriptor->Ports[x].SATAStatus >> 8) & 0xF;
        if(!isActive) continue;    

        //Port is implemented and is Active. -> Get Type.
        if(Descriptor->Ports[x].Signature == SATA_SIGNATURE_ATA && Index == Count)
        {
            return &Descriptor->Ports[x];
        }
        else Count++;
        
        continue;
    }

    return NULL;
}

//SATA drive usage
static uint32_t SATAgetCommandSlot(sata_drive Drive)
{   
    uint32_t Slot = (Drive->SATAACTIVE | Drive->CommandIssue);
    for(uint32_t x = 0; x < 32; x++)
    {
        if(!(Slot & (1 << x))) return x;
    }    

    return UINT32_MAX;
}

static void SATAstartCommandEngine(sata_drive Drive)
{
    while(Drive->CommandAndStatus & (SATA_COMMAND_CMD | SATA_COMMAND_FIS));

    volatile uint32_t CommandAndStatus = Drive->CommandAndStatus;
    CommandAndStatus |= SATA_COMMAND_FISENABLE;
    Drive->CommandAndStatus = CommandAndStatus;

    while(!(Drive->CommandAndStatus & SATA_COMMAND_FIS));

    CommandAndStatus = Drive->CommandAndStatus;
    CommandAndStatus |= SATA_COMMAND_START;
    Drive->CommandAndStatus = CommandAndStatus;

    while(!(Drive->CommandAndStatus & SATA_COMMAND_CMD));
    return;
}

static void SATAstopCommandEngine(sata_drive Drive)
{
    //Disabling processing of command queues.
    volatile uint32_t CommandAndStatus = Drive->CommandAndStatus;
    CommandAndStatus &= (UINT32_MAX - SATA_COMMAND_START);
    Drive->CommandAndStatus = CommandAndStatus;

    while(Drive->CommandAndStatus & SATA_COMMAND_CMD);

    //Disabling received FISes
    CommandAndStatus = Drive->CommandAndStatus;
    CommandAndStatus &= (UINT32_MAX - SATA_COMMAND_FISENABLE);
    Drive->CommandAndStatus = CommandAndStatus;

    while(Drive->CommandAndStatus & SATA_COMMAND_FIS);
    return;
}

static void SATArebasePort(sata_drive Drive, size_t CommandListLocation, size_t FISListLocation, size_t CommandTableLocation)
{
    //Turning off HBA engine to Relocate the command list and FIS
    SATAstopCommandEngine(Drive);

    Drive->CommandListBaseAddress = CommandListLocation;
    Drive->CommandListBaseAddressUpper = 0;

    memset_s((int8_t*)Drive->CommandListBaseAddress, 0, 1024);

    Drive->FISBaseAddress = FISListLocation;
    Drive->FISBaseAddressUpper = 0;

    memset_s((int8_t*)Drive->FISBaseAddress, 0, 256);

    CommandHeaderDescriptor* CommandHeader = (CommandHeaderDescriptor*)Drive->CommandListBaseAddress;
    for(uint32_t x = 0; x < 32; x++)
    {
        CommandHeader[x].PhysicalRegionDescriptorSize = 8;
        CommandHeader[x].CommandTableBaseAddress = CommandTableLocation * 256;
        CommandHeader[x].CommandTableBaseAddressUpper = 0;

        memset_s((int8_t*)CommandHeader[x].CommandTableBaseAddress, 0, 256);
    }

    SATAstartCommandEngine(Drive);
    return;
}

static void SATAgetDriveInformation(sata_drive Drive, uint8_t* BufferLocation)
{
    Drive->InterruptStatus = -1;

    uint32_t CommandSlot = SATAgetCommandSlot(Drive);
    if(CommandSlot == UINT32_MAX) return;

    CommandHeaderDescriptor* CommandHeader = (CommandHeaderDescriptor*)Drive->CommandListBaseAddress;
    CommandHeader += CommandSlot;
    CommandHeader->CommandFISLength = sizeof(FISHostToDevice) / 4;
    CommandHeader->Write = 0;
    CommandHeader->PhysicalRegionDescriptorEntryCount = 1;

    CommandTableDescriptor* CommandTable = (CommandTableDescriptor*)CommandHeader->CommandTableBaseAddress;
    memset_s((int8_t*)CommandTable, 0, sizeof(CommandTableDescriptor) + (CommandHeader->PhysicalRegionDescriptorEntryCount * sizeof(PhysicalRegionDescriptor)));

	CommandTable->PhysicalRegionBuffer[0].DataBaseAddress = (uint32_t)BufferLocation;
	CommandTable->PhysicalRegionBuffer[0].DataByteCount = 511;	// 512 bytes per sector
	CommandTable->PhysicalRegionBuffer[0].InterruptOnCompletion = 1;

    FISHostToDevice* CommandFIS = (FISHostToDevice*)&CommandTable->CommandFIS;
    
    CommandFIS->FISType = FIS_REGISTER_HOST2DEVICE;
    CommandFIS->isCommand = 1;
    CommandFIS->Command = COMMANDTYPE_IDENTIFY;
	
    CommandFIS->LBA1 = (uint8_t)0;
	CommandFIS->LBA2 = (uint8_t)0;
	CommandFIS->LBA3 = (uint8_t)0;
	
    CommandFIS->Device = 0;
 
	CommandFIS->LBA4 = (uint8_t)0;
	CommandFIS->LBA5 = (uint8_t)0;
	CommandFIS->LBA6 = (uint8_t)0;
 
	CommandFIS->Count1 = 0;
	CommandFIS->Count2 = 0;

    while(Drive->TaskFileData & (SATA_DEV_BUSY | SATA_DEV_DRQ));

    Drive->CommandIssue = 1 << CommandSlot;

    while(1)
    {
        if((Drive->CommandIssue & (1 << CommandSlot)) == 0) break;
    }

    return;
}

uint32_t SATAinitDrive(sata_drive Drive, uint8_t AHCIIndex, uint8_t DriveIndex)
{
    //Cannot deal with disk drives rn sowwy.
    if(Drive->CommandAndStatus & SATA_COMMAND_ATAPI) return 0;
    
    //Relocating the Command List and FIS List.
    size_t CommandListLocation = SATA_COMMANDLIST_LOCATION(AHCIIndex, DriveIndex);
    size_t FISListLocation = SATA_FISLIST_LOCATION(AHCIIndex, DriveIndex);
    size_t CommandTableLocation = SATA_COMMANDTABLE_LOCATION(AHCIIndex, DriveIndex);

    SATArebasePort(Drive, CommandListLocation, FISListLocation, CommandTableLocation);
    
    //Using next AHCI index as Temporary Storage.
    uint16_t* Buffer = (uint16_t*)SATA_COMMANDLIST_LOCATION(AHCIIndex + 1, DriveIndex);
    //VGAprintf("SATA Info Buffer Location: : %x \n", Buffer);

    SATAgetDriveInformation(Drive, (uint8_t*)Buffer);
    VGAprintf("Cylinder Count: %x, Head Count: %x, Sector Count: %x \n", Buffer[1], Buffer[3], Buffer[6]);    
    VGAprintf("DMA Supported: %d, LBA Supported: %d \n", (Buffer[49] & (1 << 8)) >> 8, (Buffer[49] & (1 << 9)) >> 9);
    return 0;
}

void SATAwriteDisk(sata_drive Drive, uint8_t* BufferLocation, uint32_t SectorLow, uint16_t SectorHigh, uint32_t SectorCount)
{
    Drive->InterruptStatus = -1;

    uint32_t CommandSlot = SATAgetCommandSlot(Drive);
    if(CommandSlot == -1) return;

    CommandHeaderDescriptor* CommandHeader = (CommandHeaderDescriptor*)Drive->CommandListBaseAddress;
    CommandHeader += CommandSlot;

    CommandHeader->CommandFISLength = sizeof(FISHostToDevice) / 4;
    
    CommandHeader->Write = 1;
    
    CommandHeader->PhysicalRegionDescriptorEntryCount = (uint16_t)((SectorCount -1 ) >> 4) + 1;

    CommandTableDescriptor* CommandTable = (CommandTableDescriptor*)CommandHeader->CommandTableBaseAddress;
    memset_s((int8_t*)CommandTable, 0, sizeof(CommandTableDescriptor) + ((CommandHeader->PhysicalRegionDescriptorEntryCount - 1) * sizeof(PhysicalRegionDescriptor)));

    size_t x = 0;
	for (; x < CommandHeader->PhysicalRegionDescriptorEntryCount-1; x++)
	{
		CommandTable->PhysicalRegionBuffer[x].DataBaseAddress = (uint32_t) BufferLocation;
		CommandTable->PhysicalRegionBuffer[x].DataByteCount = (8 * 1024) - 1;	// 8K bytes (this value should always be set to 1 less than the actual value)
		CommandTable->PhysicalRegionBuffer[x].InterruptOnCompletion = 1;
		BufferLocation += 4*1024;	// 4K words
		SectorCount -= 16;	        // 16 sectors
	}
    
	// Last entry
	CommandTable->PhysicalRegionBuffer[x].DataBaseAddress = (uint32_t) BufferLocation;
	CommandTable->PhysicalRegionBuffer[x].DataByteCount = (SectorCount << 9) - 1;	// 512 bytes per sector
	CommandTable->PhysicalRegionBuffer[x].InterruptOnCompletion = 1;

    FISHostToDevice* CommandFIS = (FISHostToDevice*)CommandTable->CommandFIS;
    
    CommandFIS->FISType = FIS_REGISTER_HOST2DEVICE;
    CommandFIS->isCommand = 1;
    CommandFIS->Command = COMMANDTYPE_DMA_WRITEEXT;
	
    CommandFIS->LBA1 = (uint8_t)SectorLow;
	CommandFIS->LBA2 = (uint8_t)(SectorLow >> 8);
	CommandFIS->LBA3 = (uint8_t)(SectorLow >> 16);
	
    CommandFIS->Device = 1<<6;	// LBA mode
 
	CommandFIS->LBA4 = (uint8_t)(SectorLow >> 24);
	CommandFIS->LBA5 = (uint8_t)SectorHigh;
	CommandFIS->LBA6 = (uint8_t)(SectorHigh>>8);
 
	CommandFIS->Count1 = SectorCount & 0xFF;
	CommandFIS->Count2 = (SectorCount >> 8) & 0xFF;

    while(Drive->TaskFileData & (SATA_DEV_BUSY | SATA_DEV_DRQ));

    Drive->CommandIssue = 1 << CommandSlot;

    while(1)
    {
        if((Drive->CommandIssue & (1 << CommandSlot)) == 0) break;
    }

    return;
}

void SATAreadDisk(sata_drive Drive, uint8_t* BufferLocation, uint32_t SectorLow, uint16_t SectorHigh, uint32_t SectorCount)
{
    Drive->InterruptStatus = -1;

    uint32_t CommandSlot = SATAgetCommandSlot(Drive);
    if(CommandSlot == -1) return;

    CommandHeaderDescriptor* CommandHeader = (CommandHeaderDescriptor*)Drive->CommandListBaseAddress;
    CommandHeader += CommandSlot;

    CommandHeader->CommandFISLength = sizeof(FISHostToDevice) / 4;
    
    CommandHeader->Write = 0;
    
    CommandHeader->PhysicalRegionDescriptorEntryCount = (uint16_t)((SectorCount -1 ) >> 4) + 1;

    CommandTableDescriptor* CommandTable = (CommandTableDescriptor*)CommandHeader->CommandTableBaseAddress;
    memset_s((int8_t*)CommandTable, 0, sizeof(CommandTableDescriptor) + ((CommandHeader->PhysicalRegionDescriptorEntryCount - 1) * sizeof(PhysicalRegionDescriptor)));

    size_t x = 0;
	for (; x < CommandHeader->PhysicalRegionDescriptorEntryCount-1; x++)
	{
		CommandTable->PhysicalRegionBuffer[x].DataBaseAddress = (uint32_t) BufferLocation;
		CommandTable->PhysicalRegionBuffer[x].DataByteCount = (8 * 1024) - 1;	// 8K bytes (this value should always be set to 1 less than the actual value)
		CommandTable->PhysicalRegionBuffer[x].InterruptOnCompletion = 1;
		BufferLocation += 4*1024;	// 4K words
		SectorCount -= 16;	        // 16 sectors
	}

	// Last entry
	CommandTable->PhysicalRegionBuffer[x].DataBaseAddress = (uint32_t) BufferLocation;
	CommandTable->PhysicalRegionBuffer[x].DataByteCount = (SectorCount << 9) - 1;	// 512 bytes per sector
	CommandTable->PhysicalRegionBuffer[x].InterruptOnCompletion = 1;

    FISHostToDevice* CommandFIS = (FISHostToDevice*)&CommandTable->CommandFIS;
    
    CommandFIS->FISType = FIS_REGISTER_HOST2DEVICE;
    CommandFIS->isCommand = 1;
    CommandFIS->Command = COMMANDTYPE_DMA_READEXT;
	
    CommandFIS->LBA1 = (uint8_t)SectorLow;
	CommandFIS->LBA2 = (uint8_t)(SectorLow >> 8);
	CommandFIS->LBA3 = (uint8_t)(SectorLow >> 16);
	
    CommandFIS->Device = 1<<6;	// LBA mode
 
	CommandFIS->LBA4 = (uint8_t)(SectorLow >> 24);
	CommandFIS->LBA5 = (uint8_t)SectorHigh;
	CommandFIS->LBA6 = (uint8_t)(SectorHigh>>8);
 
	CommandFIS->Count1 = SectorCount & 0xFF;
	CommandFIS->Count2 = (SectorCount >> 8) & 0xFF;

    while(Drive->TaskFileData & (SATA_DEV_BUSY | SATA_DEV_DRQ));

    Drive->CommandIssue = 1 << CommandSlot;

    while(1)
    {
        if((Drive->CommandIssue & (1 << CommandSlot)) == 0) break;
    }

    return;
}

uint8_t SATAwriteCD(sata_drive Drive, uint8_t* BufferLocation, uint32_t SectorLow, uint16_t SectorHigh, uint32_t SectorCount)
{
    Drive->InterruptStatus = -1;

    uint32_t CommandSlot = SATAgetCommandSlot(Drive);
    if(CommandSlot == -1) return 1;

    CommandHeaderDescriptor* CommandHeader = (CommandHeaderDescriptor*)Drive->CommandListBaseAddress;
    CommandHeader += CommandSlot;

    CommandHeader->CommandFISLength = sizeof(FISHostToDevice) / 4;
    
    CommandHeader->Write = 1;
    
    CommandHeader->PhysicalRegionDescriptorEntryCount = (uint16_t)((SectorCount -1 ) >> 4) + 1;

    CommandTableDescriptor* CommandTable = (CommandTableDescriptor*)CommandHeader->CommandTableBaseAddress;
    memset_s((int8_t*)CommandTable, 0, sizeof(CommandTableDescriptor) + ((CommandHeader->PhysicalRegionDescriptorEntryCount - 1) * sizeof(PhysicalRegionDescriptor)));

    size_t x = 0;
	for (; x < CommandHeader->PhysicalRegionDescriptorEntryCount-1; x++)
	{
		CommandTable->PhysicalRegionBuffer[x].DataBaseAddress = (uint32_t) BufferLocation;
		CommandTable->PhysicalRegionBuffer[x].DataByteCount = (8 * 1024) - 1;
		CommandTable->PhysicalRegionBuffer[x].InterruptOnCompletion = 1;
		BufferLocation += 4*1024;
		SectorCount -= 16;
	}
    
	// Last entry
	CommandTable->PhysicalRegionBuffer[x].DataBaseAddress = (uint32_t) BufferLocation;
	CommandTable->PhysicalRegionBuffer[x].DataByteCount = (SectorCount << 9) - 1;
	CommandTable->PhysicalRegionBuffer[x].InterruptOnCompletion = 1;

    FISHostToDevice* CommandFIS = (FISHostToDevice*)&CommandTable->CommandFIS;
    
    CommandFIS->FISType = FIS_REGISTER_HOST2DEVICE;
    CommandFIS->isCommand = 1;
    CommandFIS->Command = COMMANDTYPE_DMA_WRITEEXT;
	
    CommandFIS->LBA1 = (uint8_t)SectorLow;
	CommandFIS->LBA2 = (uint8_t)(SectorLow >> 8);
	CommandFIS->LBA3 = (uint8_t)(SectorLow >> 16);
	
    CommandFIS->Device = 1 << 6;	// LBA mode
 
	CommandFIS->LBA4 = (uint8_t)(SectorLow >> 24);
	CommandFIS->LBA5 = (uint8_t)SectorHigh;
	CommandFIS->LBA6 = (uint8_t)(SectorHigh >> 8);
 
	CommandFIS->Count1 = SectorCount & 0xFF;
	CommandFIS->Count2 = (SectorCount >> 8) & 0xFF;

    while(Drive->TaskFileData & (SATA_DEV_BUSY | SATA_DEV_DRQ));

    Drive->CommandIssue = 1 << CommandSlot;

    while(1)
        if((Drive->CommandIssue & (1 << CommandSlot)) == 0) break;

    return 0;
}