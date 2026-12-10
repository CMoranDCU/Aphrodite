#!/bin/bash
nasm -f bin Bootloader/Boot.asm -o Boot.bin

gcc -c Bootloader/Entry.c -o3 -Wall -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o Kernel.o
gcc -c Driver/SERIAL.c -o3 -Wall -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o SERIAL.o
gcc -c Driver/VGA.c -o3 -Wall -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o VGA.o
gcc -c Driver/SATA.c -o3 -Wall -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o SATA.o
gcc -c Driver/PCI.c -o3 -Wall -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o PCI.o
gcc -c Driver/ETH.c -o3 -Wall -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o ETH.o
gcc -c Driver/CMOS.c -o3 -Wall -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o CMOS.o
gcc -c Driver/ACPI.c -o3 -Wall -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o ACPI.o
gcc -c Driver/PIC.c -o3 -Wall -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o PIC.o

gcc -c Kernel/string.c -o3 -Wall -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o string.o
gcc -c Kernel/stdio.c -o3 -Wall -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o stdio.o
gcc -c Kernel/stdlib.c -o3 -Wall -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o stdlib.o

gcc -c Assembly/Assembly.c -o3 -Wall -ffreestanding -fno-pie -nostdlib -nostdinc -m32 -o Assembly.o

ld -m elf_i386 -T Script.ld Kernel.o VGA.o SERIAL.o SATA.o PCI.o ETH.o CMOS.o ACPI.o PIC.o string.o stdio.o stdlib.o Assembly.o -o Despair.bin
cat Boot.bin Despair.bin > build/DespairOS.bin

rm Kernel.o VGA.o SERIAL.o SATA.o PCI.o ETH.o CMOS.o ACPI.o PIC.o string.o stdio.o stdlib.o Assembly.o 
rm Boot.bin Despair.bin

qemu-system-i386 -fda build/DespairOS.bin -drive id=disk,file=build/Disk.img,if=none \
  -cpu core2duo                                  \
  -m 32M                                         \
  -serial stdio                                  \
  -smp 1                                         \
  -usb                                           \
  -vga std                                       \
  -device e1000,netdev=network0,mac=52:54:00:6a:40:f8 -netdev tap,id=network0,ifname=tap299,script=no,downscript=no \
  -device ahci,id=ahci                           \
  -device ide-hd,drive=disk,bus=ahci.0           \
  -enable-kvm                                    
