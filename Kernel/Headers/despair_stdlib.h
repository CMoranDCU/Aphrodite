#include "despair_stdint.h"
#define NULL (void*)0

//Memory Allocation.
void* malloc(size_t Size);
void free(void* Buffer);

//Environment
void exit(uint32_t Exitcode);
void abort(void);