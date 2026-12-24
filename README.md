# rewindOS 1.0

**A custom x86_64 PC operating system with a Windows-inspired desktop.**

rewindOS is an independent operating system project. It is not based on the Windows kernel. The goal is to build a complete desktop OS with its own kernel, userland, applications and eventually a Windows executable compatibility subsystem.

## Current development status

**Version:** 1.0  
**Track:** Remake  
**Architecture:** x86_64  
**Kernel:** Freestanding C  
**Boot protocol:** Limine  
**Assembly:** NASM (reserved for architecture-specific routines)

The first remake milestone is a bootable UEFI/BIOS ISO that initializes a framebuffer and draws the initial rewindOS desktop shell. This is an early development build, not a finished desktop operating system.

## Build requirements

On Debian or Ubuntu:

```sh
sudo apt update
sudo apt install build-essential gcc nasm xorriso mtools git
make setup
make iso
```

The output image is:

```
build/rewindOS-1.0.iso
```

Run it in QEMU:

```sh
qemu-system-x86_64 -m 256M -cdrom build/rewindOS-1.0.iso
```

For UEFI testing, use OVMF and attach the ISO as a CD-ROM.

## Repository layout

- `src/kernel.c` — kernel entry point and framebuffer desktop bring-up.
- `include/limine.h` — Limine boot protocol definitions.
- `limine.conf` — boot menu configuration.
- `linker.ld` — kernel ELF layout.
- `.github/workflows/build.yml` — automated ISO build.

## Roadmap

1. Boot and framebuffer initialization.
2. Interrupt handling, physical memory manager and virtual memory.
3. Keyboard and mouse input.
4. Window manager and interactive desktop.
5. Filesystem, processes and native applications.
6. Networking and browser.
7. PE executable loader and Windows API compatibility layer.

Windows `.exe` compatibility is a future goal. It is not implemented in this initial build.

## Safety

rewindOS is experimental software. Test it in a virtual machine with disposable disks. Do not use it for sensitive data or everyday computing.

## License

The project is licensed under the MIT License. The bundled Limine header retains its own BSD Zero Clause license.
