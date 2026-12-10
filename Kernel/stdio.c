#include "Headers/despair_stdio.h"
#include "Headers/despair_stdlib.h"

FILE* fopen(uint8_t* File, uint8_t OpenType)
{
    FILE* FilePtr = (FILE*)malloc(sizeof(FILE));
    if(!FilePtr) return NULL;

    switch(OpenType)
    {
        case FOPEN_READ:
            
        break;

        case FOPEN_WRITE:

        break;

        case FOPEN_APPEND:

        break;

    }

    return FilePtr;
}