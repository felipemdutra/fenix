PROJECT_ROOT := $(CURDIR)

CC = i686-elf-gcc
ASM = nasm

BUILD = build
ISO = iso

CFLAGS = -ffreestanding -O2 -Wall -Wextra -m32 -I$(PROJECT_ROOT)
ASMFLAGS = -f elf32
LDFLAGS = -ffreestanding -nostdlib -lgcc -T linker.ld

KERNEL = fenix.elf
ISO_IMAGE = fenix.iso

# find all source files recursively
C_SRCS = $(shell find . -name "*.c" -not -path "./$(BUILD)/*")
ASM_SRCS = $(shell find . -name "*.asm" -not -path "./$(BUILD)/*" -o -name "*.s" -not -path "./$(BUILD)/*")

# convert to object files
C_OBJS = $(patsubst ./%.c, $(BUILD)/%.o, $(C_SRCS))
ASM_OBJS = $(patsubst ./%.asm, $(BUILD)/%.o, $(ASM_SRCS))
ASM_OBJS += $(patsubst ./%.s, $(BUILD)/%.o, $(filter %.s, $(ASM_SRCS)))

OBJS = $(ASM_OBJS) $(C_OBJS)

# default target
all: $(ISO_IMAGE)

# create ISO
$(ISO_IMAGE): $(BUILD)/$(KERNEL) grub.cfg
	@mkdir -p $(ISO)/boot/grub
	cp $(BUILD)/$(KERNEL) $(ISO)/boot/
	cp grub.cfg $(ISO)/boot/grub/
	grub-mkrescue -o $@ $(ISO)

# link
$(BUILD)/$(KERNEL): $(OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) -o $@ $(OBJS)
	@echo "Linked: $@"

# compile c files
$(BUILD)/%.o: ./%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "CC: $<"

# compile assembly files (.asm extension)
$(BUILD)/%.o: ./%.asm
	@mkdir -p $(dir $@)
	$(ASM) $(ASMFLAGS) $< -o $@
	@echo "NASM: $<"

# compile assembly files (.s extension)
$(BUILD)/%.o: ./%.s
	@mkdir -p $(dir $@)
	$(ASM) $(ASMFLAGS) $< -o $@
	@echo "NASM: $<"

# GRUB config
grub.cfg:
	@echo 'menuentry "Fenix" {' > grub.cfg
	@echo '  multiboot /boot/$(KERNEL)' >> grub.cfg
	@echo '  boot' >> grub.cfg
	@echo '}' >> grub.cfg

clean:
	rm -rf $(BUILD) $(ISO) grub.cfg $(ISO_IMAGE)

# run with QEMU
run: $(ISO_IMAGE)
	qemu-system-i386 -cdrom $(ISO_IMAGE)

.PHONY: all clean run

