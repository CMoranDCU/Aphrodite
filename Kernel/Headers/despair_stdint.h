#pragma once

//Definitions.
#define UINT8_MAX   0xFF
#define UINT16_MAX  0xFFFF
#define UINT32_MAX  0xFFFFFFFF
#define UINT64_MAX  0xFFFFFFFFFFFFFFFF

//Types for both 32bit & 64bit.
typedef unsigned int    uint32_t;
typedef unsigned short  uint16_t;
typedef unsigned char   uint8_t;

typedef int     int32_t;
typedef short   int16_t;
typedef char    int8_t;

//Include 64bit & Set size_t.
#ifdef  DESPAIR_64BIT
typedef unsigned long int uint64_t;
typedef signed long int int64_t;

typedef uint64_t size_t;
#else
typedef uint32_t size_t;
#endif