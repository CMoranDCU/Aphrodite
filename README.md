# Aphrodite

A hobby operating system written from scratch in C and x86 assembly. It has its own bootloader, a small kernel library and native drivers for real PC hardware: an AHCI (SATA) storage driver, PCI enumeration, ACPI table parsing, an Intel e1000 network card driver and an in-progress xHCI USB driver.

Aphrodite runs in QEMU and can be booted two ways: from its own bootloader, or through GRUB using the Multiboot standard.

> Internally the kernel image is called **Despair** (`Despair.bin`, `Despair.o`).

## Features

**Boot**
- Custom 16-bit real-mode bootloader (`Bootloader/Boot.asm`) that switches the CPU into 32-bit protected mode and jumps to the kernel
- Alternative Multiboot entry point (`Bootloader/Multiboot.asm`) for booting with GRUB or `qemu -kernel`
- Interrupt Descriptor Table setup (`Bootloader/IDT.c`)

**Storage**
- AHCI driver (`Driver/SATA.c`): finds the AHCI controller over PCI, rebases ports, and starts and stops command engines
- Reads and writes disk sectors with DMA through AHCI command slots
- Drive abstraction layer (`Kernel/IO.c`) that lists the attached drives and reads and writes them by sector

**Hardware and platform**
- PCI bus enumeration (`Driver/PCI.c`)
- ACPI: finds the RSDP and parses the DSDT, MADT and other tables, with a basic AML decoder (`Driver/ACPI.c`, `Driver/AML.c`)
- Intel e1000 network card: finds the device, reads the EEPROM and reads the MAC address (`Driver/ETH.c`)
- xHCI USB host controller set-up and command queue (`Driver/USB.c`, in progress)
- Programmable Interrupt Controller (`Driver/PIC.c`), CMOS real-time clock (`Driver/CMOS.c`)
- VGA text output and serial port logging (`Driver/VGA.c`, `Driver/SERIAL.c`)
- CPU feature detection with `CPUID`, including AES-NI support

**Kernel library**
- Freestanding replacements for the C standard library: `string`, `stdio` (with `printf`-style formatting), `stdlib`, `stdint`, `stdbool` and `stdarg` (`Kernel/`)

**Cryptography**
- AES key schedule for AES-128, AES-192 and AES-256 (`Libs/AES.c`), the basis for virtual disk encryption

## Project structure

```
Bootloader/   Real-mode bootloader, Multiboot entry, kernel entry point, IDT
Kernel/       Freestanding C library and drive I/O layer
Driver/       Hardware drivers (SATA/AHCI, PCI, ACPI/AML, e1000, USB, PIC, CMOS, VGA, serial)
Libs/         AES implementation
Assembly/     Inline-assembly helpers (port I/O, CPUID and similar)
ISO/boot/     GRUB configuration for the Multiboot build
Script.ld             Linker script for the custom bootloader build
MultibootScript.ld    Linker script for the Multiboot build
```

## Building and running

### Requirements

- Linux (or WSL)
- `nasm`
- `gcc` with 32-bit support (on Debian/Ubuntu: `gcc-multilib`)
- GNU `ld` (binutils)
- `qemu-system-i386`
- Optional: `grub-file`, to check the Multiboot image

### Create the virtual disks

The QEMU commands attach raw disk images from `build/`. Create them once:

```bash
mkdir -p build
qemu-img create -f raw build/Disk.img 64M
qemu-img create -f raw build/Zoinks.img 64M   # second disk, Multiboot build only
```

### Option 1: Multiboot build (recommended)

```bash
./BuildMultiboot.sh
```

This compiles the kernel, links it with `MultibootScript.ld`, checks it is a valid Multiboot image and starts QEMU with two AHCI disks, xHCI USB devices and serial output in your terminal.

### Option 2: Custom bootloader build

```bash
./Build.sh
```

This assembles the bootloader, links the kernel as a flat binary with `Script.ld`, joins them into `build/DespairOS.bin` and boots it in QEMU.

This script also uses KVM (`-enable-kvm`) and a TAP network interface (`tap299`) for the e1000 card. If you don't have those set up, remove the `-enable-kvm` line and the `-device e1000 ... -netdev tap ...` line.

## What you should see

On boot, Aphrodite prints its start-up checks to the VGA screen and the serial port:

- CPU features (APIC, MSRs, AES-NI, hypervisor)
- Available memory
- ACPI tables found (DSDT, MADT, PCIe)
- The network card and its MAC address
- The AHCI controller and drive count, followed by a test write and read-back of a disk sector

## Roadmap

- [ ] Virtual disk encryption using the AES-NI instructions
- [ ] File system on top of the AHCI driver
- [ ] Complete the xHCI USB driver (keyboard and mouse input)
- [ ] 64-bit long mode

## Author

Chloe Moran, [github.com/CMoranDCU](https://github.com/CMoranDCU)
