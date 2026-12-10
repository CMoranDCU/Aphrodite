ENTRY(kernel_start)
OUTPUT_FORMAT(binary)

SECTIONS
{
    . = 0x7E00;
    .text : {
        *(.text*)
        *(.rodata*)
    }

    .bss : 
    {
        *(.bss*)
    }

    .data : 
    {
        *(.data*)
    }
}