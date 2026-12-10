#include "Headers/ACPI.h"
#include "../Assembly/Assembly.h"

#include "../Driver/Headers/PIC.h"
#include "../Driver/Headers/VGA.h"

#include "../Kernel/Headers/despair_string.h"
#include "../Kernel/Headers/despair_stdlib.h"

#define EBDA_START_ADDRESS      0x00080000
#define EBDA_END_ADDRESS        EBDA_START_ADDRESS + 1024
#define EBDA_LOOP_COUNT         (1024 / 16)

#define RSDP_START_ADDRESS      0x000E0000 
#define RSDP_END_ADDRESS        0x000FFFFF
#define RSDP_LOOP_COUNT         (RSDP_END_ADDRESS - RSDP_START_ADDRESS) / 16

#define RSDP_CHECKSUM_OFFSET    8
#define RSDP_OEM_OFFSET         RSDP_CHECKSUM_OFFSET + 1
#define RSDP_REVISION_OFFSET    RSDP_OEM_OFFSET + 6
#define RSDP_ADDRESS_OFFSET     RSDP_REVISION_OFFSET + 1
#define RSDP_SIZE               20

#define XSDP_LENGTH_OFFSET      RSDP_SIZE
#define XSDP_ADDRESS_OFFSET     RSDP_SIZE + 4

#define RSDT_SIZE               32
#define RSDT_LENGTH_OFFSET      4

#define MADT_SIZE               0x24

static uint8_t ACPIperformChecksum(int8_t* Buffer, size_t Length)
{
    size_t Value = 0;
    
    for(size_t x = 0; x < Length; x++)
        Buffer[x] += Value;


    if(Value & 0xFF) return 0;
    else return 1;
}

RSDPDescriptor* ACPIgetRSDP(void)
{
    int8_t RSDPSignature[] = "RSD PTR "; 
    uint8_t Revision = 0;
    uint32_t RSDTPointer = 0;
    int8_t* SignatureAddress = 0;

    //The EBTA InterruptStatus 16-byte aligned => EBTA_START_ADDRESS + (x * 16) = New Address
    for(size_t x = 0; x < EBDA_LOOP_COUNT; x++)
    {
        SignatureAddress = (int8_t*)(EBDA_START_ADDRESS + (x * 16));

        if(!memcmp_s(RSDPSignature, SignatureAddress, strlen(RSDPSignature))) continue;
        
        //Calculating Checksum.
        size_t Value = 0;
        for(uint8_t x = 0; x < RSDP_SIZE; x++) 
            Value += *(SignatureAddress + x);


        if((Value & 0xFF)) continue;

        Revision = *(SignatureAddress + RSDP_REVISION_OFFSET);      
        
        if(Revision)
        {
            RSDTPointer = *((uint32_t*)(SignatureAddress + XSDP_ADDRESS_OFFSET));
            VGAprintf("Using ACPI Revision 2.0 at Address: %x \n", RSDTPointer);
        } 
        else
        {
            RSDTPointer = *((uint32_t*)(SignatureAddress + RSDP_ADDRESS_OFFSET));
            VGAprintf("Using ACPI Revision 1.0 at Address: %x \n", RSDTPointer);
        } 

        break;
    }
    
    if(RSDTPointer)
    {
        if(!ACPIperformChecksum(SignatureAddress, sizeof(FADTDescriptor))) return NULL;
        else return (RSDPDescriptor*)SignatureAddress;
    } 

    //Scanning Memory region if still not found.
    for(size_t x = 0; x < RSDP_LOOP_COUNT; x++)
    {
        SignatureAddress = (int8_t*)(RSDP_START_ADDRESS + (x * 16));
        
        if(!memcmp_s(RSDPSignature, SignatureAddress, strlen(RSDPSignature))) continue;
        
        //Calculating Checksum.
        size_t Value = 0;
        for(uint8_t x = 0; x < RSDP_SIZE; x++) 
            Value += *(SignatureAddress + x);

        if((Value & 0xFF)) continue;
        
        Revision = *(SignatureAddress + RSDP_REVISION_OFFSET);      

        if(Revision)
        {
            RSDTPointer = *((uint32_t*)(SignatureAddress + XSDP_ADDRESS_OFFSET));
            VGAprintf("Using ACPI Revision 2.0 at Address: %x \n", RSDTPointer);
        } 
        else
        {
            RSDTPointer = *((uint32_t*)(SignatureAddress + RSDP_ADDRESS_OFFSET));
            VGAprintf("Using ACPI Revision 1.0 at Address: %x \n", RSDTPointer);
        } 

        break;
    }

    if(!ACPIperformChecksum(SignatureAddress, sizeof(FADTDescriptor))) return NULL;
    else return (RSDPDescriptor*)SignatureAddress;
}

FADTDescriptor* ACPIgetFADT(RSDPDescriptor* Descriptor)
{
    int8_t RDSTString[] = "RSDT";
    int8_t FADTString[] = "FACP";

    if(!Descriptor || !memcmp_s(RDSTString, (int8_t*)Descriptor->RSDTAddress, strlen(RDSTString))) return NULL;

    uint32_t Length = *((uint32_t*)(Descriptor->RSDTAddress + RSDT_LENGTH_OFFSET));

    for(size_t x = 0; x < ((Length - RSDT_SIZE) / 4); x++)
    {
        //Gives pointer to next structure.
        uint32_t Pointer = *((uint32_t*)(Descriptor->RSDTAddress + RSDT_SIZE + (x * 4)));

        if(!Pointer || Pointer <= 0x000FFFFF) continue;
        if(!memcmp_s(FADTString, (int8_t*)Pointer, 4)) continue;

        //Found FADT.
        if(!ACPIperformChecksum((int8_t*)Pointer, sizeof(FADTDescriptor))) return NULL;
        else return (FADTDescriptor*)Pointer;
    }

    return NULL;
}

DSDTDescriptor* ACPIgetDSDT(FADTDescriptor* Descriptor)
{
    int8_t FADTString[] = "FACP";
    if(!memcmp_s(FADTString, Descriptor->Signature, 4) || !Descriptor) return NULL;

    DSDTDescriptor* DSDT = (DSDTDescriptor*)Descriptor->DSDTDescriptor;
    
    if(!ACPIperformChecksum((int8_t*)DSDT, sizeof(DSDTDescriptor))) return NULL;
    else return DSDT;
}

MADTDescriptor* ACPIgetMADT(RSDPDescriptor* Descriptor)
{
    int8_t RDSTString[] = "RSDT";
    int8_t MADTString[] = "APIC";

    if(!memcmp_s(RDSTString, (int8_t*)Descriptor->RSDTAddress, strlen(RDSTString)) || !Descriptor) return NULL;

    uint32_t Length = *((uint32_t*)(Descriptor->RSDTAddress + RSDT_LENGTH_OFFSET));

    for(size_t x = 0; x < ((Length - RSDT_SIZE) / 4); x++)
    {
        //Gives pointer to next structure.
        uint32_t Pointer = *((uint32_t*)(Descriptor->RSDTAddress + RSDT_SIZE + (x * 4)));

        if(!memcmp_s(MADTString, (int8_t*)Pointer, 4)) continue;

        //Found FADT.
        if(!ACPIperformChecksum((int8_t*)Pointer, sizeof(MADTDescriptor))) return NULL;
        else
        {
            MADTDescriptor* MDescriptor = (MADTDescriptor*)Pointer;

            //The chip has built-in 8259 pics,
            //need to mask them.
            if(MDescriptor->Flags & 0b1 && MDescriptor->LocalAPICAddress)
            {
                VGAprintf("Masking and disabling the 8259 PIC.\n");
                PICmaskAll();
                PICdisable();
            } 

            return MDescriptor;
        } 
    }

    return NULL;
}

void* ACPIfindRecord(MADTDescriptor* Descriptor, size_t Index, uint8_t RecordType)
{
    if(!Descriptor) return NULL;
    
    uint8_t* DescriptorLocation = (uint8_t*)Descriptor;
    uint8_t* Data = (uint8_t*)(DescriptorLocation + 0x2C);

    size_t x = 0, Count = 0;
    while(x < Descriptor->Length - 0x2C)
    {
        if(RecordType != Data[x])
        {
            x += Data[x + 1];
            continue;
        } 

        if(Index != Count)
        {
            Count++;   
            x += Data[x + 1]; 
            continue;
        }

        return (void*)(Data + x);
    }

    return NULL;
}

MCFGDescriptor* ACPIgetMCFG(RSDPDescriptor* Descriptor)
{
    int8_t RDSTString[] = "RSDT";
    int8_t MCFGString[] = "MCFG";

    if(!memcmp_s(RDSTString, (int8_t*)Descriptor->RSDTAddress, strlen(RDSTString)) || !Descriptor) return NULL;

    uint32_t Length = *((uint32_t*)(Descriptor->RSDTAddress + RSDT_LENGTH_OFFSET));

    for(size_t x = 0; x < ((Length - RSDT_SIZE) / 4); x++)
    {
        //Gives pointer to next structure.
        uint32_t Pointer = *((uint32_t*)(Descriptor->RSDTAddress + RSDT_SIZE + (x * 4)));

        if(!memcmp_s(MCFGString, (int8_t*)Pointer, 4)) continue;

        //Found FADT.
        if(!ACPIperformChecksum((int8_t*)Pointer, sizeof(MCFGDescriptor))) return NULL;
        else
        {
            MCFGDescriptor* MDescriptor = (MCFGDescriptor*)Pointer;
            return MDescriptor;
        } 
    }

    return NULL;
}

void ACPIpowerOff(void)
{
    //Specific to QEMU. (Testing)
    ASM_OUTW(0x604, 0x2000);
    return;
}