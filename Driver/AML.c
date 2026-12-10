#include "Headers/AML.h"
#include "../Kernel/Headers/despair_string.h"
#include "../Kernel/Headers/despair_stdlib.h"

//Simply for debugging.
#include "Headers/VGA.h"

typedef enum _AMLOpcodes
{
 ZERO_OP       = 0x00,
 ONE_OP        = 0x01,
 ALIAS_OP      = 0x06,
 NAME_OP       = 0x08,

//Operations
 INIT_OP       = 0x5B, //This one is used as an extension to operations like SCOPE DEVICE AND PACKAGE.
 MUTEX_OP      = 0x01,
 EVENT_OP      = 0x02,
 CONDREFOF_OP  = 0x12,
 CREATEFIELD_OP= 0x13,
 LOADTABLE_OP  = 0x1F,
 LOAD_OP       = 0x20,
 STALL_OP      = 0x21,
 SLEEP_OP      = 0x22,
 ACQUIRE_OP    = 0x23,
 SIGNAL_OP     = 0x24,
 WAIT_OP       = 0x25,
 RESET_OP      = 0x26,
 RELEASE_OP    = 0x27,


 SCOPE_OP      = 0x10,
 BUFFER_OP     = 0x11,
 PACKAGE_OP    = 0x12,
 VARPACKAGE_OP = 0x13,
 METHOD_OP     = 0x14,

//Prefixes to Values.
 BYTE_PREFIX   = 0x0A,
 WORD_PREFIX   = 0x0B,
 DWORD_PREFIX  = 0x0C,
 STRING_PREFIX = 0x0D,
 QWORD_PREFIX  = 0x0E,

//Arithmetic Operations.
 ADD_OP        = 0x72,
 SUBTRACT_OP   = 0x74,	
 MULTIPLY_OP   = 0x77,	
 DIVIDE_OP     = 0x78,	
 MOD_OP        = 0x85,

 INCREMENT_OP  = 0x75,
 DECREMENT_OP  = 0x76,	

 LSHIFT_OP     = 0x79,	
 RSHIFT_OP     = 0x7A,	
 AND_OP        = 0x7B,	
 NAND_OP       = 0x7C,	
 OR_OP         = 0x7D,	
 NOR_OP        = 0x7E,	
 XOR_OP        = 0x7F,	
 NOT_OP        = 0x80,	

 CONCAT_OP     = 0x73
} AMLOpcodes;

#define AML_DATATYPE_64BIT  0x02
#define AML_DATATYPE_32BIT  0x01

static uint8_t DataTypeSize = 0;

#define AML_TYPE_DESCRIPTION_SIZE   0x01

typedef enum _AMLTypes
{
    AML_TYPE_BYTE   = 0x0A,
    AML_TYPE_WORD   = 0x0B,
    AML_TYPE_DWORD  = 0x0C,
    AML_TYPE_QWORD  = 0x0E,

    AML_TYPE_STRING = 0x0D
} AMLTypes;

static uint8_t AMLisValidType(int8_t* Buffer)
{
    switch(*Buffer)
    {
        case AML_TYPE_BYTE:     return 1;
        case AML_TYPE_WORD:     return 2;
        case AML_TYPE_DWORD:    return 4;
        case AML_TYPE_QWORD:    return 8;
        
        case AML_TYPE_STRING:   return strlen(Buffer + 1);
        
        default:                return 0;
    }

    return 0;
}

//Getting the Definition Block Table.
AMLTableDescriptor* AMLgetTable(int8_t* Buffer, size_t BufferSize, int8_t* Signature)
{
    for(size_t x = 0; x < 0; x++)
    {
        //strlen(Signature) == 4
        if(!memcmp_s(Buffer, Signature, 4)) return (AMLTableDescriptor*)x;
        continue;
    }

    return (AMLTableDescriptor*)NULL;
}

size_t AMLparseTableToObjects(AMLTableDescriptor* Table, size_t TableLength, AMLObjectDescriptor* Objects, size_t MaxObjects)
{
    //Ensuring no trolling is occurring.
    if(!Table || TableLength < sizeof(AMLTableDescriptor)) return 0;

    if(Table->ComplianceRevision > 2) DataTypeSize = AML_DATATYPE_64BIT;
    else DataTypeSize = AML_DATATYPE_32BIT;

    VGAprintf("Parsing Table, Compliance Revision: %x \n", Table->ComplianceRevision);

    //Offsetting from Table Descriptor.
    int8_t* Buffer = ((int8_t*)Table) + sizeof(AMLTableDescriptor);
    size_t ObjectCount = 0, DeviceCount = 0;

    for(size_t x = 0; x < TableLength - sizeof(AMLTableDescriptor); x++)
    {
        size_t NewOffset = 0;

        switch(Buffer[x])
        {
            case NAME_OP:
            {
                VGAprintf("Found a Name Object.\n");
                memcpy_s(Buffer + 1, Objects[ObjectCount].Name, 4);
                
                NewOffset += 4;

                uint8_t Size = AMLisValidType(&Buffer[x + 1 + NewOffset]);

                if(!Size)
                {
                    VGAprintf("Error at Index: %x \n", x + 1 + NewOffset);
                    while(1);
                }

                Objects[ObjectCount].DataType = Size;

                NewOffset++;

                Objects->Data = (void*)(Buffer + x + 1 + NewOffset);

                NewOffset += Size;
                x += NewOffset;
                continue;
            }

            case SCOPE_OP:
            {
                VGAprintf("Found Scope Operator.\n");
                break;
            }

            case INIT_OP:
            {
                VGAprintf("Found Extension.\n");
                break;
            }
        }
    }

    return 0;
}

//Offset Parameter means I don't have to calculate where the buffer should be.
static size_t AMLdecodePackageLength(uint8_t* Buffer, uint8_t* Offset, size_t BufferSize)
{
    size_t PackageLength = 0;

    if(!(Buffer[0] & 0xC0))
    {
        *Offset = 1;
        return (Buffer[0] & 0x1F);
    } 

    *Offset = (Buffer[0] >> 6) + 1;

    for(uint8_t x = 0; x < ((Buffer[0] >> 6) + 1); x++)
    {
        uint8_t Value = Buffer[x] & 0x7;
        PackageLength |= (Value << (((Buffer[0] >> 6) - x) * 4)); 
    }

    return PackageLength;
}

size_t AMLfindType(int8_t* Buffer, size_t BufferSize, uint8_t AMLType)
{
    for(uint32_t x = 0; x < BufferSize; x++)
    {
        if(Buffer[x] != INIT_OP) continue;
        if(Buffer[++x] != AMLType) continue;

        VGAprintf("Found AML Type at offset: %d \n", x);
        //We've found the AML Operation we want, return it's Offset.
        return x;
    }

    return UINT32_MAX;
}

AMLDeviceDescriptor AMLparseDevice(uint8_t* Buffer, size_t BufferSize)
{
    AMLDeviceDescriptor Descriptor = {0};
    if(Buffer[0] != INIT_OP || Buffer[1] != AML_DEVICE_OP) return Descriptor;

    uint8_t PackageDecodeLength = 0;
    Descriptor.PackageLength = AMLdecodePackageLength(Buffer + 2, &PackageDecodeLength, BufferSize);
    VGAprintf("Package Length: %d \n", Descriptor.PackageLength);

    if(!Descriptor.PackageLength) return Descriptor; 

    //Getting the Name.
    return Descriptor;
}