# SecureOS-64 Makefile
# Build configuration for SecureOS-64 kernel

# ============================================================================
# Configuration
# ============================================================================

# Compiler and tools
CC = x86_64-elf-gcc
AS = nasm
LD = x86_64-elf-ld
OBJCOPY = x86_64-elf-objcopy
OBJDUMP = x86_64-elf-objdump
AR = x86_64-elf-ar

# Compiler flags
CFLAGS = -O0 -g3 -Wall -Wextra -std=c99 -nostdlib -nostartfiles -nodefaultlibs
CFLAGS += -fno-builtin -fno-stack-protector -fno-omit-frame-pointer
CFLAGS += -ffunction-sections -fdata-sections
CFLAGS += -Ikernel

# Assembler flags
ASFLAGS = -f elf64 -g dwarf2

# Linker flags
LDFLAGS = -nostdlib -nodefaultlibs

# Virtualization
QEMU = qemu-system-x86_64
QEMU_FLAGS = -m 512M -smp 2 -enable-kvm -serial stdio
QEMU_DEBUG_FLAGS = $(QEMU_FLAGS) -gdb tcp::1234 -S
GDB = gdb

# Directories
SRC_DIR = kernel
BOOT_DIR = bootloader
DRIVERS_DIR = drivers
FS_DIR = filesystem
MEMORY_DIR = memory
BUILD_DIR = build
BIN_DIR = bin
ISO_DIR = iso
TESTS_DIR = tests

# Output files
KERNEL_ELF = $(BUILD_DIR)/kernel.elf
KERNEL_SYM = $(BUILD_DIR)/kernel.sym
BOOTLOADER_BIN = $(BUILD_DIR)/boot.bin
OS_ISO = $(BIN_DIR)/os.iso
DISK_IMG = $(BIN_DIR)/disk.img

# Source files
KERNEL_C_SRC = $(wildcard $(SRC_DIR)/*.c)
KERNEL_ASM_SRC = $(wildcard $(SRC_DIR)/*.asm)
DRIVERS_C_SRC = $(wildcard $(DRIVERS_DIR)/*.c)
FS_C_SRC = $(wildcard $(FS_DIR)/*.c)
MEMORY_C_SRC = $(wildcard $(MEMORY_DIR)/*.c)
BOOT_ASM_SRC = $(BOOT_DIR)/boot.asm
TEST_SRC = $(TESTS_DIR)/test_framework.c

# Object files
KERNEL_C_OBJ = $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(KERNEL_C_SRC))
KERNEL_ASM_OBJ = $(patsubst $(SRC_DIR)/%.asm, $(BUILD_DIR)/%.o, $(KERNEL_ASM_SRC))
DRIVERS_OBJ = $(patsubst $(DRIVERS_DIR)/%.c, $(BUILD_DIR)/%.o, $(DRIVERS_C_SRC))
FS_OBJ = $(patsubst $(FS_DIR)/%.c, $(BUILD_DIR)/%.o, $(FS_C_SRC))
MEMORY_OBJ = $(patsubst $(MEMORY_DIR)/%.c, $(BUILD_DIR)/%.o, $(MEMORY_C_SRC))
BOOT_OBJ = $(BUILD_DIR)/boot.o
TEST_OBJ = $(BUILD_DIR)/test_framework.o

# ============================================================================
# Phony Targets
# ============================================================================

.PHONY: all clean build kernel bootloader iso run debug help test

# ============================================================================
# Default Target
# ============================================================================

all: kernel bootloader iso

help:
	@echo "SecureOS-64 Build System"
	@echo ""
	@echo "Available targets:"
	@echo "  make all      - Build complete OS (kernel + bootloader + ISO)"
	@echo "  make kernel   - Build kernel only"
	@echo "  make bootloader - Build bootloader only"
	@echo "  make iso      - Create bootable ISO image"
	@echo "  make run      - Run OS in QEMU"
	@echo "  make debug    - Run OS in QEMU with GDB debugging"
	@echo "  make test     - Build and run test suite"
	@echo "  make clean    - Clean build artifacts"
	@echo "  make help     - Show this help message"

# ============================================================================
# Build Directories
# ============================================================================

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(BIN_DIR):
	@mkdir -p $(BIN_DIR)

$(ISO_DIR):
	@mkdir -p $(ISO_DIR)

# ============================================================================
# Bootloader
# ============================================================================

$(BUILD_DIR)/boot.o: $(BOOT_ASM_SRC) | $(BUILD_DIR)
	$(AS) $(ASFLAGS) -o $@ $<

bootloader: $(BUILD_DIR)/boot.o
	@echo "[BOOTLOADER] Creating bootloader..."
	$(OBJCOPY) -O binary $(BUILD_DIR)/boot.o $(BOOTLOADER_BIN)
	@echo "[BOOTLOADER] Created: $(BOOTLOADER_BIN)"

# ============================================================================
# Kernel C Code
# ============================================================================

$(BUILD_DIR)/kernel.o: $(SRC_DIR)/kernel.c | $(BUILD_DIR)
	@echo "[CC] Compiling $<..."
	$(CC) $(CFLAGS) -I$(DRIVERS_DIR) -I$(FS_DIR) -I$(MEMORY_DIR) -c -o $@ $<

# Drivers
$(BUILD_DIR)/drivers.o: $(DRIVERS_DIR)/drivers.c | $(BUILD_DIR)
	@echo "[CC] Compiling $<..."
	$(CC) $(CFLAGS) -I$(SRC_DIR) -I$(FS_DIR) -I$(MEMORY_DIR) -c -o $@ $<

# Filesystem
$(BUILD_DIR)/filesystem.o: $(FS_DIR)/filesystem.c | $(BUILD_DIR)
	@echo "[CC] Compiling $<..."
	$(CC) $(CFLAGS) -I$(SRC_DIR) -I$(DRIVERS_DIR) -I$(MEMORY_DIR) -c -o $@ $<

# Memory Management
$(BUILD_DIR)/memory_manager.o: $(MEMORY_DIR)/memory_manager.c | $(BUILD_DIR)
	@echo "[CC] Compiling $<..."
	$(CC) $(CFLAGS) -I$(SRC_DIR) -I$(DRIVERS_DIR) -I$(FS_DIR) -c -o $@ $<

# ============================================================================
# Kernel Assembly
# ============================================================================

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.asm | $(BUILD_DIR)
	@echo "[AS] Assembling $<..."
	$(AS) $(ASFLAGS) -o $@ $<

# ============================================================================
# Kernel Linking
# ============================================================================

$(KERNEL_ELF): $(KERNEL_C_OBJ) $(KERNEL_ASM_OBJ) $(DRIVERS_OBJ) $(FS_OBJ) $(MEMORY_OBJ)
	@echo "[LD] Linking kernel..."
	$(LD) $(LDFLAGS) -Tkernel/linker.ld -o $@ $^ -Map=$(BUILD_DIR)/kernel.map
	@echo "[LD] Kernel created: $@"

# Generate symbol table
$(KERNEL_SYM): $(KERNEL_ELF)
	$(OBJDUMP) --syms $< > $@

kernel: $(KERNEL_ELF) $(KERNEL_SYM)

# ============================================================================
# Test Build
# ============================================================================

$(BUILD_DIR)/test_framework.o: $(TESTS_DIR)/test_framework.c | $(BUILD_DIR)
	@echo "[CC] Compiling test framework..."
	$(CC) $(CFLAGS) -c -o $@ $<

# ============================================================================
# ISO Image
# ============================================================================

iso: bootloader kernel | $(ISO_DIR) $(BIN_DIR)
	@echo "[ISO] Creating ISO image..."
	@mkdir -p $(ISO_DIR)/boot/grub
	@cp $(BOOTLOADER_BIN) $(ISO_DIR)/boot/
	@cp $(KERNEL_ELF) $(ISO_DIR)/boot/kernel.elf
	@echo 'menuentry "SecureOS-64" { multiboot2 /boot/kernel.elf; boot }' > $(ISO_DIR)/boot/grub/grub.cfg
	grub-mkimage -c $(ISO_DIR)/boot/grub/grub.cfg -o $(ISO_DIR)/boot/grub/core.img \
		-O i386-pc biosdisk part_msdos ext2
	@echo "[ISO] Created: $(OS_ISO)"

# ============================================================================
# QEMU Execution
# ============================================================================

run: kernel
	@echo "[QEMU] Starting emulator..."
	$(QEMU) $(QEMU_FLAGS) -kernel $(KERNEL_ELF)

debug: kernel
	@echo "[QEMU] Starting emulator with GDB..."
	@echo "Connect with: $(GDB) $(KERNEL_ELF)"
	@echo "  > target remote localhost:1234"
	@echo "  > continue"
	$(QEMU) $(QEMU_DEBUG_FLAGS) -kernel $(KERNEL_ELF)

# ============================================================================
# Testing
# ============================================================================

test: kernel $(BUILD_DIR)/test_framework.o
	@echo "[TEST] Running test suite..."
	# For now, run kernel which will include tests
	$(QEMU) $(QEMU_FLAGS) -kernel $(KERNEL_ELF)

# ============================================================================
# Cleaning
# ============================================================================

clean:
	@echo "[CLEAN] Removing build artifacts..."
	@rm -rf $(BUILD_DIR)
	@rm -rf $(BIN_DIR)
	@rm -rf $(ISO_DIR)
	@echo "[CLEAN] Done"

# ============================================================================
# Debug Targets
# ============================================================================

.PHONY: disasm disasm-kernel disasm-boot symbols

disasm-kernel: $(KERNEL_ELF)
	$(OBJDUMP) -d $< > kernel.asm

disasm-boot: $(BUILD_DIR)/boot.o
	$(OBJDUMP) -d $< > boot.asm

symbols: $(KERNEL_SYM)
	@cat $<

# ============================================================================
# Info Targets
# ============================================================================

.PHONY: info config

info:
	@echo "SecureOS-64 Build Configuration"
	@echo "================================"
	@echo "CC:           $(CC)"
	@echo "AS:           $(AS)"
	@echo "LD:           $(LD)"
	@echo "CFLAGS:       $(CFLAGS)"
	@echo "ASFLAGS:      $(ASFLAGS)"
	@echo "LDFLAGS:      $(LDFLAGS)"
	@echo ""
	@echo "Source Files:"
	@echo "  C:          $(KERNEL_C_SRC)"
	@echo "  ASM:        $(KERNEL_ASM_SRC)"
	@echo ""
	@echo "Output Files:"
	@echo "  Kernel:     $(KERNEL_ELF)"
	@echo "  Bootloader: $(BOOTLOADER_BIN)"
	@echo "  ISO:        $(OS_ISO)"

# ============================================================================
# Default Fallback
# ============================================================================

%:
	@echo "Unknown target: $@"
	@echo "Try 'make help' for available targets"
