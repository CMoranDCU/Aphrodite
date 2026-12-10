#!/bin/bash
nasm -f elf32 Bootloader/Multiboot.asm -o Boot.o

gcc -c Bootloader/Entry.c -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o Kernel.o

gcc -c Driver/VGA.c -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o VGA.o
gcc -c Driver/SERIAL.c -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o SERIAL.o
gcc -c Driver/USB.c -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o USB.o
gcc -c Driver/SATA.c -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o SATA.o
gcc -c Driver/PCI.c -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o PCI.o
gcc -c Driver/ETH.c -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o ETH.o
gcc -c Driver/CMOS.c -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o CMOS.o

gcc -c Driver/ACPI.c -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o ACPI.o
gcc -c Driver/AML.c -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o AML.o

gcc -c Driver/PIC.c -o3 -Wall -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o PIC.o

gcc -c Kernel/string.c -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o string.o
gcc -c Kernel/stdio.c -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o stdio.o
gcc -c Kernel/stdlib.c -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o stdlib.o
gcc -c Kernel/IO.c -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o IO.o


gcc -c Assembly/Assembly.c -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o Assembly.o

ld -m elf_i386 Boot.o Kernel.o VGA.o SERIAL.o IO.o USB.o SATA.o PCI.o ETH.o CMOS.o ACPI.o AML.o PIC.o string.o stdio.o stdlib.o Assembly.o -T MultibootScript.ld -o ISO/boot/Despair.o
rm Kernel.o VGA.o SERIAL.o USB.o SATA.o IO.o PCI.o ETH.o CMOS.o ACPI.o AML.o PIC.o string.o stdio.o stdlib.o Assembly.o Boot.o

grub-file --is-x86-multiboot ISO/boot/Despair.o
echo $?

qemu-system-i386 -kernel ISO/boot/Despair.o      \
  -drive id=disk1,file=build/Zoinks.img,if=none  \
  -drive id=disk2,file=build/Disk.img,if=none    \
  \
  -cpu core2duo                                  \
  -m 32M                                         \
  -no-reboot                                     \
  -serial stdio                                  \
  -smp 1                                         \
  -vga std                                       \
  \
  -device qemu-xhci,id=xhci                      \
  -device usb-mouse,bus=xhci.0                   \
  -device usb-kbd,bus=xhci.0                     \
  \
  -device ahci,id=ahci                           \
  -device ide-hd,drive=disk1,bus=ahci.0          \
  -device ide-hd,drive=disk2,bus=ahci.1          