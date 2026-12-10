#include "Assembly.h"

uint32_t ASM_INL(uint16_t Port)
{
    uint32_t ReturnValue;
    asm volatile ( "inl %1, %0"
                   : "=a"(ReturnValue)
                   : "Nd"(Port)
                   : "memory");
    
    return ReturnValue;
}

void ASM_OUTL(uint16_t Port, uint32_t Address)
{
    asm volatile ( "outl %0, %1" : : "a"(Address), "Nd"(Port) :"memory");
    return;
}

uint16_t ASM_INW(uint16_t Port)
{
    uint16_t ReturnValue;
    asm volatile ( "inw %1, %0"
                   : "=a"(ReturnValue)
                   : "Nd"(Port)
                   : "memory");
    
    return ReturnValue;
}

void ASM_OUTW(uint16_t Port, uint16_t Address)
{
    asm volatile ( "outw %0, %1" : : "a"(Address), "Nd"(Port) :"memory");
    return;
}

uint8_t ASM_INB(uint16_t Port)
{
    uint8_t ReturnValue;
    asm volatile ( "inb %1, %0"
                   : "=a"(ReturnValue)
                   : "Nd"(Port)
                   : "memory");
    
    return ReturnValue;
}

void ASM_OUTB(uint16_t Port, uint8_t Address)
{
    asm volatile ( "outb %0, %1" : : "a"(Address), "Nd"(Port) :"memory");
    return;
}

void ASM_IRET(void)
{
    asm volatile("iret");
    return;
}

void ASM_RDMSR(uint32_t MSR, asm_msr OutputBuffer)
{
    asm volatile ("rdmsr" 
                : "=a" (OutputBuffer[0]),
                  "=d" (OutputBuffer[1])
                : "c" (MSR) 
                );

    return;
}

void ASM_WRMSR(uint32_t MSR, asm_msr InputBuffer)
{
    asm volatile ("wrmsr"
    : 
    : "a" (InputBuffer[0]),
      "d" (InputBuffer[1]),
      "c" (MSR)
    );

    return;
}

void ASM_LIDT(uint32_t Location)
{
    asm volatile ("lidt %0"
                 : 
                 : "m"(Location)
                 );

    return;
}

void ASM_CPUID(uint32_t Opcode, asm_cpuid OutputBuffer)
{
    asm volatile("cpuid" 
    : "=a" (OutputBuffer[0]),
      "=b" (OutputBuffer[1]),
      "=c" (OutputBuffer[2]),
      "=d" (OutputBuffer[3])
    : "a" (Opcode)
    );
    
    return;
}

uint32_t ASM_RDRAND(void)
{
    uint32_t Value = 0;

    asm volatile ("rdrand %%eax" 
    :   "=a" (Value)
    :
    );
    
    return Value;
}

uint32_t ASM_RDSEED(void)
{
    uint32_t Value = 0;

    asm volatile ("rdseed %%eax" 
    : "=a" (Value)
    :
    );

    return Value;
}

void ASM_DUMPREG(asm_regdump Registers)
{
    asm volatile (""
        : "=a"(Registers[0]),
          "=b" (Registers[1]),
          "=c" (Registers[2]),
          "=d" (Registers[3])
        :);
    return;
}  

void ASM_BKPT(void)
{
    asm volatile ("xchg %bx, %bx");
    return;
}

void ASM_HALT(void)
{
    asm volatile ("hlt");
    return;
}
