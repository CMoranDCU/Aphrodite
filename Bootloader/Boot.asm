[bits 16]
[org 0x7C00]
; Init
jmp 0x00:B_Start

B_Start:
mov sp, B_Start
jmp _Startup

; GDT Table
GBLDT:
.null_descriptor: 
    dq 0
 
.code_descriptor:
    dw 0xFFFF           ; limit low
    dw 0                ; base low
    db 0                ; base middle
    db 0x9A             ; access
    db 0b01001111       ; granularity
    db 0                ; base high
 
.data_descriptor:        
    dw 0xFFFF           ; limit low (Same as code)
    dw 0                ; base low
    db 0                ; base middle
    db 0x92             ; access
    db 0b01001111       ; granularity
    db 0                ; base high

.pointer:
    dw $ - GBLDT - 1    ; limit (Size of GDT)
    dd GBLDT   

_Startup:
; Set Video Mode
mov ax, 0x0003
int 0x10

; Where do we want to store kernel? (0x7E00)
mov bx, 0x7E00

; Read the Next Sector of the Disk.
mov al, 50
mov dh, 0
mov ch, 0
mov cl, 2

mov ah, 0x02
int 0x13

; Setting of A20 line
mov ax, 0x2401
int 0x15

; Disable Interrupts 
cli

; Set up GDT
lgdt [GBLDT.pointer]

; Enabling Protected mode.
mov eax, cr0 
or al, 1
mov cr0, eax

; Flushing CS register.
jmp 0x08:Clear

[bits 32]
; Clearing the other segment registers.
Clear:
mov ax, 0x10
mov ds, ax
mov es, ax
mov fs, ax
mov gs, ax
mov ss, ax

; Creating IDT



; The Location of Kernel.
jmp 0x7e00
hlt

; Magic Number.
times 510 - ($ - $$) db 0
dw 0xAA55