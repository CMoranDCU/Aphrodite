#include "../../Kernel/Headers/despair_stdint.h"

#define AML_TABLESIGNATURE_DSDT "DSDT"
#define AML_TABLESIGNATURE_SSDT "SSDT"

typedef enum _AMLDeviceTypes
{
    DEVICE_TYPE_HPET    = 0x01,
} AMLDeviceTypes;

typedef enum _AMLOperationTypes
{
    AML_DEVICE_OP = 0x82,
    AML_TIMER_OP  = 0x33
};

typedef struct _AMLTableDescriptor
{
    int8_t Signature[4];

    //Value > 2 => 64bit Arithmetic.
    uint8_t ComplianceRevision;

    int8_t OEMID[6];
    int8_t TableID[8];

    int32_t OEMRevision;    
} AMLTableDescriptor;

typedef union _AMLData
{
    uint32_t Interger;
} AMLData;

typedef struct _AMLObjectDescriptor
{
    int8_t Name[4];
    
    uint8_t DataType;
    void* Data;    
} AMLObjectDescriptor;

typedef struct _AMLDeviceDescriptor
{
    size_t PackageLength;

    int8_t Name[8];
} AMLDeviceDescriptor;

AMLTableDescriptor* AMLgetTable(int8_t* Buffer, size_t BufferSize, int8_t* Signature);
//size_t AMLparseTableToObjects(AMLTableDescriptor* Table, AMLObjectDescriptor* Objects, size_t MaxObjects);

size_t AMLfindType(int8_t* Buffer, size_t Size, uint8_t AMLType);
AMLDeviceDescriptor AMLparseDevice(uint8_t* Buffer, size_t BufferSize);