#include "../../Kernel/Headers/despair_stdint.h"

#define	SATA_SIGNATURE_ATA		0x00000101	// SATA drive
#define	SATA_SIGNATURE_ATAPI	0xEB140101	// SATAPI drive
#define	SATA_SIGNATURE_SEMB		0xC33C0101	// Enclosure management bridge
#define	SATA_SIGNATURE_PM		0x96690101	// Port multiplier

typedef volatile struct _AbarPortDescriptor
{
	uint32_t CommandListBaseAddress;			// 0x00, command list base address, 1K-byte aligned
	uint32_t CommandListBaseAddressUpper;		// 0x04, command list base address upper 32 bits
	uint32_t FISBaseAddress;					// 0x08, FIS base address, 256-byte aligned
	uint32_t FISBaseAddressUpper;				// 0x0C, FIS base address upper 32 bits
	uint32_t InterruptStatus;					// 0x10, interrupt status
	uint32_t InterruptEnable;					// 0x14, interrupt enable
	uint32_t CommandAndStatus;					// 0x18, command and status
	uint32_t Reserved1;							// 0x1C, Reserved
	uint32_t TaskFileData;						// 0x20, task file data
	uint32_t Signature;							// 0x24, signature
	
	uint32_t SATAStatus;						// 0x28, SATA status (SCR0:SStatus)
	uint32_t SATAControl;						// 0x2C, SATA control (SCR2:SControl)
	uint32_t SATAError;							// 0x30, SATA error (SCR1:SError)
	uint32_t SATAACTIVE;						// 0x34, SATA active (SCR3:SActive)
	
	uint32_t CommandIssue;						// 0x38, command issue
	uint32_t SATANotification;					// 0x3C, SATA notification (SCR4:SNotification)
	uint32_t FISSwitchControl;					// 0x40, FIS-based switch control
	uint32_t Reserved2[11];						// 0x44 ~ 0x6F, Reserved
	uint32_t Vendor[4];							// 0x70 ~ 0x7F, vendor specific
} AbarPortDescriptor;
 
typedef volatile struct _AbarDescriptor
{
	// 0x00 - 0x2B, Generic Host Control
	uint32_t HostCapability1;		// 0x00, Host capability
	uint32_t GlobalHostControl;		// 0x04, Global host control
	uint32_t InterruptStatus;		// 0x08, Interrupt status
	uint32_t ImplementedPorts;		// 0x0C, Port implemented
	uint32_t Version;				// 0x10, Version

	uint32_t ccc_ctl;				// 0x14, Command completion coalescing control
	uint32_t ccc_pts;				// 0x18, Command completion coalescing ports
	
	uint32_t em_loc;				// 0x1C, Enclosure management location
	uint32_t em_ctl;				// 0x20, Enclosure management control
	
	uint32_t HostCapability2;		// 0x24, Host capabilities extended
	uint32_t BIOSHandoff;			// 0x28, BIOS/OS handoff control and status
 
	// 0x2C - 0x9F, Reserved
	uint8_t  rsv[0xA0-0x2C];
 
	// 0xA0 - 0xFF, Vendor specific registers
	uint8_t  vendor[0x100-0xA0];
 
	// 0x100 - 0x10FF, Port control registers
	AbarPortDescriptor	Ports[32];	// 1 ~ 32
} AbarDescriptor;

typedef AbarPortDescriptor* sata_drive; 
typedef uint8_t* sata_abar;

sata_abar SATAgetABAR(uint8_t Bus, uint8_t Device);

size_t SATAgetDriveCount(sata_abar ABAR);
sata_drive SATAgetDrive(sata_abar ABAR, uint8_t Index);

uint32_t SATAinitDrive(sata_drive Drive, uint8_t AHCIIndex, uint8_t DriveIndex);

void SATAwriteDisk(sata_drive Drive, uint8_t* BufferLocation, uint32_t SectorLow, uint16_t SectorHigh, uint32_t SectorCount);
void SATAreadDisk(sata_drive Drive, uint8_t* BufferLocation, uint32_t SectorLow, uint16_t SectorHigh, uint32_t SectorCount);

uint8_t SATAwriteCD(sata_drive Drive, uint8_t* BufferLocation, uint32_t SectorLow, uint16_t SectorHigh, uint32_t SectorCount);
uint8_t SATAreadCD(sata_drive Drive, uint8_t* BufferLocation, uint32_t SectorLow, uint16_t SectorHigh, uint32_t SectorCount);
