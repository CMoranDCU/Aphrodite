#include "despair_stdint.h"

#define FOPEN_READ      0x01
#define FOPEN_WRITE     0x02
#define FOPEN_APPEND    0x03

typedef struct _FILE
{
    size_t* BufferStart;
    size_t* BufferEnd;

    //File Attributes
    uint8_t FileType;
} FILE;

FILE* fopen(uint8_t* File, uint8_t OpenType);

size_t fwrite(FILE* File, void* Buffer, size_t Size);
size_t fread(FILE* File, void* Buffer, size_t Size);

uint8_t fclose(FILE* File);

void printf(uint8_t* Format, ...);