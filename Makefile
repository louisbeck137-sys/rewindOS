CC := gcc
LD := ld
BUILD := build
ISO_ROOT := $(BUILD)/iso_root
LIMINE_DIR := vendor/limine

CFLAGS := -std=gnu11 -O2 -Wall -Wextra -Werror \
          -ffreestanding -fno-stack-protector -fno-pic -fno-pie \
          -fno-omit-frame-pointer -m64 -march=x86-64 -mno-red-zone \
          -mcmodel=kernel -Iinclude
LDFLAGS := -nostdlib -static -z max-page-size=0x1000 \
           -T linker.ld --build-id=none

.PHONY: all setup kernel iso clean run

all: iso

setup:
	mkdir -p vendor
	@if [ ! -d "$(LIMINE_DIR)/.git" ]; then \
		git clone --depth=1 --branch=v8.x-binary https://github.com/limine-bootloader/limine.git "$(LIMINE_DIR)"; \
	fi
	$(MAKE) -C $(LIMINE_DIR)

kernel: $(BUILD)/rewindos.elf

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/kernel.o: src/kernel.c include/limine.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/rewindos.elf: $(BUILD)/kernel.o linker.ld
	$(LD) $(LDFLAGS) -o $@ $(BUILD)/kernel.o

iso: setup kernel
	rm -rf $(ISO_ROOT)
	mkdir -p $(ISO_ROOT)/boot/limine
	cp $(BUILD)/rewindos.elf $(ISO_ROOT)/boot/rewindos.elf
	cp limine.conf $(ISO_ROOT)/boot/limine/limine.conf
	cp $(LIMINE_DIR)/limine-bios.sys $(ISO_ROOT)/boot/limine/
	cp $(LIMINE_DIR)/limine-bios-cd.bin $(ISO_ROOT)/boot/
	cp $(LIMINE_DIR)/limine-uefi-cd.bin $(ISO_ROOT)/boot/
	xorriso -as mkisofs -R -r -J \
		-b boot/limine-bios-cd.bin \
		-no-emul-boot -boot-load-size 4 -boot-info-table \
		--efi-boot boot/limine-uefi-cd.bin \
		-efi-boot-part --efi-boot-image --protective-msdos-label \
		$(ISO_ROOT) -o $(BUILD)/rewindOS-1.0.iso
	$(LIMINE_DIR)/limine bios-install $(BUILD)/rewindOS-1.0.iso

run: iso
	qemu-system-x86_64 -m 256M -cdrom $(BUILD)/rewindOS-1.0.iso

clean:
	rm -rf $(BUILD)
