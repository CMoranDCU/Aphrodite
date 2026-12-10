section .multiboot
%define MAGIC_NUMBER    0x1BADB002
%define FLAGS           0x00000003

align 4
; Magic Number
MagicNumber dd MAGIC_NUMBER

; Flags
Flags dd FLAGS

; Checksum
Checksum dd - (MAGIC_NUMBER + FLAGS)

section .bss
align 16

stack:
resb 0x100000 
.stack_end:

section .data
GDT:
.GDT_Null:
dq 0x00000000

.GDT_CodeSegment:
    dw 0xFFFF           ; limit low
    dw 0                ; base low
    db 0                ; base middle
    db 0x9A             ; access
    db 0b01001111       ; granularity
    db 0                ; base high
.GDT_DataSegment:
    dw 0xFFFF           ; limit low (Same as code)
    dw 0                ; base low
    db 0                ; base middle
    db 0x92             ; access
    db 0b01001111       ; granularity
    db 0                ; base high
.pointer:
    dw $ - GDT - 1    ; limit (Size of GDT)
    dd GDT   

section .text
global _start
extern kernel_start

_start: 
; Clear Interrupts until IDT is set up.
cli

lgdt [GDT.pointer]

; Setting up Stack.
mov esp, stack

; ebx contains Multiboot information.
push ebx

call kernel_start

pop ebx
jmp $