#include "../../Kernel/Headers/despair_stdint.h"

#define ACPI_RECORD_TYPE_PROCESSORLOCALAPIC         0x00
#define ACPI_RECORD_TYPE_IOAPIC                     0x01
#define ACPI_RECORD_TYPE_INTERRUPTSOURCEOVERRIDE    0x02
#define ACPI_RECORD_TYPE_NONMASKABLEINTERRUPTSOURCE 0x03
#define ACPI_RECORD_TYPE_LOCALAPICNMI               0x04
#define ACPI_RECORD_TYPE_LOCALAPICADDRESSOVERRIDE   0x05

typedef uint8_t* rsdt_addr;
typedef uint8_t* fadt_addr;
typedef uint8_t* madt_addr;

typedef struct _RSDPDescriptor
{
    int8_t Signature[8];
    uint8_t Checksum;

    int8_t OEMID[6];
    uint8_t Revision;

    rsdt_addr RSDTAddress;
} RSDPDescriptor;

typedef struct _MADTDescriptor
{
    int8_t Signature[4];

    uint32_t Length;

    uint8_t Revision;
    uint8_t Checksum;

    int8_t OEMID[6];
    int8_t OEMIDTable[8];
    uint32_t OEMRevision;

    uint32_t CreatorID;
    uint32_t CreatorRevision;

    uint8_t* LocalAPICAddress;
    uint32_t Flags;

    //void* Records;
} MADTDescriptor;

typedef struct _FADTDescriptor
{
    //'FACP'
    int8_t Signature[4];
    
    //Total Length of Descriptor (Header + rest)
    uint32_t Length;

    uint8_t Revision;
    uint8_t Checksum;

    int8_t OEMID[6];
    int8_t OEMIDTable[8];
    uint32_t OEMRevision;

    uint32_t CreatorID;
    uint32_t CreatorRevision;

    //FADT Exclusive.
    void* FirmwareControlStructure; 
    void* DSDTDescriptor;

    uint8_t Reserved;

    uint8_t PowerManagementProfile;
    uint16_t SCIInterrupt;
    uint32_t SMICommandPort;

    uint8_t ACPIEnable;
    uint8_t ACPIDisable;

    uint8_t S4BIOSRequest;
    uint8_t PowerStateControl;

    uint32_t PowerManagementEventBlockA;
    uint32_t PowerManagementEventBlockB;
    
    uint32_t PowerManagementControlBlockA;
    uint32_t PowerManagementControlBlockB;
    uint32_t PowerManagementControlBlock2;
    
    uint32_t PowerManagementTimerBlock;
    
    uint32_t GPE0Block;
    uint32_t GPE1Block;
    uint8_t  PM1EventLength;
    uint8_t  PM1ControlLength;
    uint8_t  PM2ControlLength;
    uint8_t  PMTimerLength;
    uint8_t  GPE0Length;
    uint8_t  GPE1Length;
    uint8_t  GPE1Base;
    uint8_t  CStateControl;
    uint16_t WorstC2Latency;
    uint16_t WorstC3Latency;
    uint16_t FlushSize;
    uint16_t FlushStride;
    uint8_t  DutyOffset;
    uint8_t  DutyWidth;
    uint8_t  DayAlarm;
    uint8_t  MonthAlarm;
    uint8_t  Century;
} FADTDescriptor;

typedef struct _DSDTDescriptor
{
    //'DSDT'
    uint8_t Signature[4];
    
    //Header + size
    uint32_t Length;

    uint8_t Revision;
    uint8_t Checksum;

    uint8_t OEMID[6];
    uint8_t OEMIDTable[8];
    uint32_t OEMRevision;

    uint32_t CreatorID;
    uint32_t CreatorRevision;

    void* AMLCodeBlock;
} DSDTDescriptor;

typedef struct _ACPIRecordProcessorLocalAPIC
{
    uint8_t EntryType;
    uint8_t RecordLength;

    uint8_t ACPIProcessorID;
    uint8_t ACPIID;
    uint32_t Flags;
} ACPIRecordProcessorLocalAPIC;

typedef struct _MCFGDescriptor
{
    int8_t Signature[4];

    uint32_t Length;
    uint8_t Revision;

    uint8_t Checksum;

    int8_t OEMID[6];
    int8_t OEMIDTable[8];
    uint32_t OEMRevision;

    uint32_t CreatorID;
    uint32_t CreatorRevision;

    int8_t Reserved1[8];

    void* ConfigurationSpace;
} MCFGDescriptor;

RSDPDescriptor* ACPIgetRSDP(void);

//Need FADT to get DSDT
FADTDescriptor* ACPIgetFADT(RSDPDescriptor* Descriptor);
DSDTDescriptor* ACPIgetDSDT(FADTDescriptor* Descriptor);

MADTDescriptor* ACPIgetMADT(RSDPDescriptor* Descriptor);
void* ACPIfindRecord(MADTDescriptor* Descriptor, size_t Index, uint8_t RecordType);

//PCIe Table
MCFGDescriptor* ACPIgetMCFG(RSDPDescriptor* Descriptor);

void ACPIpowerOff(void);