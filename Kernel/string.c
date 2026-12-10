#include "Headers/despair_string.h"

void memcpy_s(int8_t* OriginalBuffer, int8_t* NewBuffer, size_t Size)
{
    for(size_t x = 0; x < Size; x++) 
        NewBuffer[x] = OriginalBuffer[x];
    
    return;
}

void memmove_s(int8_t* OriginalBuffer, int8_t* NewBuffer, size_t Size)
{
    memcpy_s(OriginalBuffer, NewBuffer, Size);
    return;
}

uint8_t memcmp_s(int8_t* OriginalBuffer, int8_t* NewBuffer, size_t Size)
{
    for(size_t x = 0; x < Size; x++)
        if(OriginalBuffer[x] != NewBuffer[x]) return 0;

    return 1;
}

size_t memchr_s(int8_t* Buffer, int8_t Byte, size_t Size)
{
    for(size_t x = 0; x < Size; x++)
        if(Buffer[x] == Byte) return x;

    return 0;
}

void memset_s(int8_t* Buffer, int8_t Byte, size_t Size)
{
    for(size_t x = 0; x < Size; x++)
    {
        Buffer[x] = Byte;
    }

    return;
}

void strcat_s(int8_t* OriginalBuffer, int8_t* CattedBuffer, size_t Size)
{
    while(*OriginalBuffer) OriginalBuffer++;

    for(size_t x = 0; x < Size; x++)
        OriginalBuffer[x] = CattedBuffer[x];
    
    return;
}

size_t strlen(int8_t* Buffer)
{
    size_t Size = 0;
    while(*Buffer++) Size++;

    return Size;
}
