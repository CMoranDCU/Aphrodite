#include "Headers/despair_stdlib.h"
#include "../Assembly/Assembly.h"

#define SYSTEM_MEMORY_START (size_t)0xA00000
#define SYSTEM_MEMORY_END   (size_t)0xFF00000
#define SYSTEM_MEMORY_SIZE  SYSTEM_MEMORY_START - SYSTEM_MEMORY_END

#define SYSTEM_BUFFER_SIZE  (size_t)0x200

static size_t BufferCount = 0;

static size_t BufferSize[SYSTEM_MEMORY_SIZE / SYSTEM_BUFFER_SIZE] = {0};
static size_t isSectorUsed[SYSTEM_MEMORY_SIZE / SYSTEM_BUFFER_SIZE] = {0};

void* malloc(size_t Size)
{
    uint8_t Sectors = (uint8_t)((Size / SYSTEM_BUFFER_SIZE) + 1);

    if(BufferCount) BufferSize[BufferCount++] = BufferSize[BufferCount - 1] + Sectors;
    else BufferSize[BufferCount++] = Sectors;

    void* Pointer = (void*)(SYSTEM_MEMORY_START + (SYSTEM_BUFFER_SIZE * Sectors));
    return Pointer;
}

void free(void* Buffer)
{
    size_t Value = (size_t)(Buffer - SYSTEM_MEMORY_START);
    Value /= SYSTEM_BUFFER_SIZE;
    return;
}

void exit(uint32_t Exitcode)
{

    return;
}

void abort(void)
{
    ASM_HALT();
    return;
}
