#include "../Kernel/Headers/despair_stdint.h"

#define ASSEMBLY_CPUIDOP_VENDORIDS  0x00
#define ASSEMBLY_CPUIDOP_FEATURES   0x01
#define ASSEMBLY_CPUIDOP_CACHETLB   0x02
#define ASSEMBLY_CPUIDOP_SERIALNO   0x03

typedef uint32_t asm_msr[2];
typedef uint32_t asm_cpuid[4];
typedef uint32_t asm_regdump[8];


uint32_t ASM_INL(uint16_t Port);
void ASM_OUTL(uint16_t Port, uint32_t Address);

uint16_t ASM_INW(uint16_t Port);
void ASM_OUTW(uint16_t Port, uint16_t Address);

uint8_t ASM_INB(uint16_t Port);
void ASM_OUTB(uint16_t Port, uint8_t Address);

void ASM_IRET(void);

void ASM_CPUID(uint32_t Opcode, asm_cpuid OutputBuffer);

void ASM_DUMPREG(asm_regdump Registers);

void ASM_LIDT(uint32_t Location);

void ASM_BKPT(void);
void ASM_HALT(void);