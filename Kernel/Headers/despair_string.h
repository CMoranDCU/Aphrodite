#include "despair_stdint.h"

void memcpy_s(int8_t* OGBuff, int8_t* NEWBuff, size_t Size);
void memset_s(int8_t* Buffer, int8_t Byte, size_t Size);
uint8_t memcmp_s(int8_t* OriginalBuffer, int8_t* NewBuffer, size_t Size);
size_t memchr_s(int8_t* Buffer, int8_t Byte, size_t Size);

void strcat_s(int8_t* OriginalBuffer, int8_t* CattedBuffer, size_t Size);
size_t strlen(int8_t* Buffer);