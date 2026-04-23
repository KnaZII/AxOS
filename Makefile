ifeq ($(origin CC), default)
CC = gcc
endif
ifeq ($(origin CC), undefined)
CC = gcc
endif

ifeq ($(origin LD), default)
LD = $(CC)
endif
ifeq ($(origin LD), undefined)
LD = $(CC)
endif

NASM ?= nasm

ifeq ($(origin AS), default)
AS = $(NASM)
endif
ifeq ($(origin AS), undefined)
AS = $(NASM)
endif

OBJCOPY ?= objcopy
QEMU ?= qemu-system-i386
ifeq ($(OS),Windows_NT)
SHELL := cmd.exe
.SHELLFLAGS := /C
PYTHON ?= python
else
PYTHON ?= python3
endif

BUILD_DIR ?= build
DIST_DIR ?= dist
KERNEL_TEST ?= 0

CFLAGS ?= -m32 -ffreestanding -fno-stack-protector -fno-pie -nostdlib -nostdinc -fno-builtin -Wall -Wextra -I include
CFLAGS += -Werror=implicit-function-declaration -Werror=int-conversion -Werror=incompatible-pointer-types -DAXOS_TEST_MODE=$(KERNEL_TEST)
ASFLAGS ?= -f elf32
BOOT_ASFLAGS ?= -f bin
LDFLAGS ?= -m32 -nostdlib -T linker.ld

CC_MACHINE := $(shell $(CC) -dumpmachine)
SYMPREFIX_DEFAULT :=
ifneq (,$(findstring mingw,$(CC_MACHINE)))
SYMPREFIX_DEFAULT := _
endif
ifneq (,$(findstring cygwin,$(CC_MACHINE)))
SYMPREFIX_DEFAULT := _
endif
SYMPREFIX ?= $(SYMPREFIX_DEFAULT)

NASM_DEFINES :=
ifneq ($(SYMPREFIX),)
NASM_DEFINES += -D C_SYMBOL_PREFIX=$(SYMPREFIX)
endif

C_SOURCES = \
	src/kernel/kernel.c \
	src/kernel/idt.c \
	src/kernel/pic.c \
	src/kernel/pit.c \
	src/kernel/task.c \
	src/kernel/paging.c \
	src/kernel/syscall.c \
	src/kernel/gdt.c \
	src/kernel/user.c \
	src/kernel/exec.c \
	src/kernel/klog.c \
	src/kernel/smoke.c \
	src/drivers/console.c \
	src/drivers/keyboard.c \
	src/drivers/serial.c \
	src/drivers/disk.c \
	src/fs/vfs.c \
	src/fs/fat.c \
	src/lib/string.c

ASM_SOURCES = src/arch/x86/kernel_entry.asm src/arch/x86/isr.asm
BOOT_SOURCE = src/arch/x86/boot.asm

C_OBJECTS = $(patsubst %.c,$(BUILD_DIR)/%.o,$(C_SOURCES))
ASM_OBJECTS = $(patsubst %.asm,$(BUILD_DIR)/%.o,$(ASM_SOURCES))

BOOT_BIN = $(BUILD_DIR)/boot.bin
KERNEL_ELF = $(BUILD_DIR)/kernel.elf
KERNEL_BIN = $(BUILD_DIR)/kernel.bin
AXOS_IMAGE = $(BUILD_DIR)/axos.img
FS_IMAGE = $(BUILD_DIR)/fs.img

QEMU_FLAGS ?= -boot a -drive format=raw,file=$(AXOS_IMAGE),if=floppy -drive format=raw,file=$(FS_IMAGE),if=ide
QEMU_DEBUG_FLAGS ?= $(QEMU_FLAGS) -s -S

all: $(AXOS_IMAGE) $(FS_IMAGE)

$(BUILD_DIR):
	$(PYTHON) scripts/mkdir.py $(BUILD_DIR)

$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(PYTHON) scripts/mkdir.py $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.asm | $(BUILD_DIR)
	$(PYTHON) scripts/mkdir.py $(dir $@)
	$(AS) $(ASFLAGS) $(NASM_DEFINES) $< -o $@

$(BOOT_BIN): $(BOOT_SOURCE) | $(BUILD_DIR)
	$(PYTHON) scripts/mkdir.py $(dir $@)
	$(AS) $(BOOT_ASFLAGS) $< -o $@

$(KERNEL_ELF): $(C_OBJECTS) $(ASM_OBJECTS) linker.ld | $(BUILD_DIR)
	$(LD) $(LDFLAGS) -o $@ $(ASM_OBJECTS) $(C_OBJECTS)

$(KERNEL_BIN): $(KERNEL_ELF) | $(BUILD_DIR)
	$(OBJCOPY) -O binary $< $@

$(AXOS_IMAGE) $(FS_IMAGE) &: $(BOOT_BIN) $(KERNEL_BIN) create_image.py | $(BUILD_DIR)
	$(PYTHON) create_image.py --boot $(BOOT_BIN) --kernel $(KERNEL_BIN) --axos $(AXOS_IMAGE) --fs $(FS_IMAGE) --calc calc.elf

run: all
	$(QEMU) $(QEMU_FLAGS)

debug: all
	$(QEMU) $(QEMU_DEBUG_FLAGS)

release: all
	$(PYTHON) scripts/release.py --input-dir $(BUILD_DIR) --output-dir $(DIST_DIR)

clean:
	$(PYTHON) scripts/clean.py --build-dir $(BUILD_DIR) --dist-dir $(DIST_DIR)

toolchain:
	@echo "CC=$(CC)"
	@echo "LD=$(LD)"
	@echo "AS=$(AS)"
	@echo "OBJCOPY=$(OBJCOPY)"
	@echo "QEMU=$(QEMU)"
	@echo "PYTHON=$(PYTHON)"
	@echo "CC_MACHINE=$(CC_MACHINE)"
	@echo "SYMPREFIX=$(SYMPREFIX)"

help:
	@echo "Цели сборки AxOS:"
	@echo "  make / make all   - собрать загрузчик, ядро и образы дисков"
	@echo "  make run          - собрать и запустить в QEMU"
	@echo "  make debug        - собрать и запустить QEMU с gdb stub (-s -S)"
	@echo "  make clean        - удалить сгенерированные артефакты"
	@echo "  make release      - собрать и подготовить релизные артефакты"
	@echo "  make toolchain    - показать выбранный toolchain"
	@echo ""
	@echo "Примеры переопределения:"
	@echo "  make CC=i686-elf-gcc LD=i686-elf-gcc"
	@echo "  make QEMU=qemu-system-i386 PYTHON=python3"
	@echo "  make KERNEL_TEST=1 run"

.PHONY: all run debug clean release toolchain help
