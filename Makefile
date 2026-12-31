# I stopped using catedra's Makefile since I wanted to try compiling and
# linking the kernel myself.
# Also protocols like multiboot2 do everything required to get to protected
# mode and then we take the wheel.
# It was fun launching from the "diskette" but no more.
#
# Also maybe use a crosscompiler?

# Kernel
BOOT_OBJ=src/bootloader/multiboot2/boot.o src/bootloader/multiboot2/multiboot2.o
SRC_OBJ=kernel.o gdt.o screen.o idt.o isr.o pic.o keyboard.o mmu.o tss.o \
				sched.o tasks.o bitmap.o terminal.o string.o stdio.o arith64.o \
				spinlock.o errno.o syscalls.o idle.o vfs.o fs/ustar.o modules.o \
				unistd.o ktasks/ktask_test.o fs/ramfs.o elf/elf.o
OBJ=$(SRC_OBJ:%=src/%)

CFLAG_GDB=-ggdb
CFLAG_OPTIMIZATION=-O0
CFLAGS=-std=c99 -m32 -march=i386 -ffreestanding -fno-pie \
			 -fno-zero-initialized-in-bss -fno-stack-protector \
			 -Wall -Wextra -pedantic

KERNEL_CFLAGS=$(CFLAGS) $(CFLAG_GDB) $(CFLAG_OPTIMIZATION)

LINKERSCRIPT=src/bootloader/multiboot2/linker.ld
MAXPAGESIZE=0x1000
LDFLAGS=-m elf_i386 -z max-page-size=$(MAXPAGESIZE) -T $(LINKERSCRIPT)

# Tasks
UTASK_ELF=src/utasks/utask_test.elf src/utasks/ashell.elf src/utasks/fibonacci.elf
# Mini-libc
UTASK_LIB=src/unistd.o src/errno.o src/arith64.o src/utasks/lib/string.o \
					src/utasks/lib/stdio.o src/utasks/lib/malloc.o

# UTASKLIBFLAGS=-Wall -pedantic -std=c99 -m32 -march=i386 -ffreestanding -g -fno-stack-protector
UTASKLIBFLAGS=$(CFLAGS) $(CFLAG_GDB) -Og
# UTASKFLAGS=-Wall -Wextra -pedantic -std=c99 -m32 -march=i386 \
#   -ffreestanding -g -fno-stack-protector
UTASKFLAGS=$(CFLAGS) $(CFLAG_GDB) -Og

TASKLINKERSCRIPT=src/utasks/lib/utask.ld
LDTASKFLAGS=-m elf_i386 #-T $(TASKLINKERSCRIPT)

TARGET_DIR=build
TARGET=fOS.elf
TARGET_BIN=fOS.bin
TARGET_SYM=fOS.sym

# CROSSCOMP=crosscompiler/i386/bin
# CC=$(CROSSCOMP)/i386-unknown-elf-cc
CC=gcc

NASM=nasm
NASMFLAGS=-felf32 -g -F DWARF

OBJCOPY=objcopy
# NM=$(CROSSCOMP)/i386-unknown-elf-nm
NM=nm

# Linkage
# LD=$(CROSSCOMP)/i386-unknown-elf-ld
LD=ld

# QEMU
PIDFILE=/tmp/qemu.pid
QEMU_ARGS=-s -S -daemonize -pidfile $(PIDFILE) -machine pc

QUIET = @

GREEN=\033[32m
RESET_FG=\033[39m

.PHONY=clean all

all: clean fOS

src/utasks/lib/%.o: src/utasks/lib/%.c
	$(CC) $(UTASKFLAGS) -c $< -o $@

src/utasks/%.o: src/utasks/%.c
	$(CC) $(UTASKFLAGS) -c $< -o $@

src/utasks/%.elf: src/utasks/%.o
	$(LD) $(LDTASKFLAGS) -g $(UTASK_LIB) $< -o $@

task_lib: $(UTASK_LIB)
	@printf "$(GREEN)----- TASK LIBRARY COMPILED SUCCESFULLY -----$(RESET_FG)\n\n"

task_elfs: $(UTASK_ELF)
	@printf "$(GREEN)----- TASK ELFS COMPILED SUCCESFULLY -----$(RESET_FG)\n\n"

utasks: task_lib task_elfs
	@echo 'User tasks - Compile into statically linked ELF32s...'

%.o: %.c
	$(CC) $(KERNEL_CFLAGS) -c $< -o $@

%.o: %.asm
	$(NASM) $(NASMFLAGS) $< -o $@

%.o: %.S
	$(CC) $(CFLAGS) -c $< -o $@

boot: $(BOOT_OBJ)
	@printf "$(GREEN)----- BOOTLOADER COMPILED SUCCESFULLY -----$(RESET_FG)\n\n"

fOS.elf: boot $(OBJ)
	$(LD) $(LDFLAGS) $(BOOT_OBJ) $(OBJ) -o $(TARGET_DIR)/$(TARGET)

target_dir:
	mkdir -p $(TARGET_DIR)

fOS.bin: target_dir utasks fOS.elf initramfs.tar
	@printf "$(GREEN)----- CREATING BOOTABLE IMAGE -----$(RESET_FG)\n"
	@echo 'Preparing GRUB'
	mkdir -p $(TARGET_DIR)/isodir/boot/grub
	cp src/bootloader/multiboot2/grub.cfg $(TARGET_DIR)/isodir/boot/grub/grub.cfg
	@echo 'Moving kernel into image'
	cp $(TARGET_DIR)/fOS.elf $(TARGET_DIR)/isodir/boot/fOS.elf
	grub-mkrescue -o $(TARGET_DIR)/$(TARGET_BIN) $(TARGET_DIR)/isodir/
	@printf "$(GREEN)----- BOOTABLE IMAGE DONE -----$(RESET_FG)\n\n"

qemu: clean fOS.bin
	@if [ -f $(PIDFILE) ]; then \
	    echo "Cerrando proceso QEMU anterior con PID: $$(cat $(PIDFILE))."; \
	    kill -9 $$(cat $(PIDFILE)) && rm -f $(PIDFILE); \
	fi
	$(OBJCOPY) --only-keep-debug $(TARGET_DIR)/$(TARGET) $(TARGET_DIR)/$(TARGET_SYM)
	$(OBJCOPY) --strip-debug $(TARGET_DIR)/$(TARGET)
	qemu-system-i386 $(QEMU_ARGS) -cdrom $(TARGET_DIR)/$(TARGET_BIN)
	gdb $(TARGET_DIR)/$(TARGET) -ex "source src/orga2.py" \
		-ex "target remote localhost:1234" \
		-ex "set disassembly-flavor intel" \
		-ex "symbol-file $(TARGET_DIR)/$(TARGET_SYM)"

fOS: qemu

initramfs.tar:
	@echo 'Making image directory'
	mkdir -p $(TARGET_DIR)/isodir
	mkdir -p $(TARGET_DIR)/initramfs
	@echo 'Moving static files into $(TARGET_DIR)/initramfs'
	cp initramfs/* $(TARGET_DIR)/initramfs/
	@echo 'Moving task ELF32s into image directory'
	cp src/utasks/*.elf $(TARGET_DIR)/initramfs/
	@echo 'Creating tar file for initramfs'
	cd $(TARGET_DIR)/initramfs && tar --format=ustar --create --file $@ *
	cp $(TARGET_DIR)/initramfs/$@ $(TARGET_DIR)/isodir/



catedra:
	make --directory=src/ gdb

seed:
	RNG=$$(head -c 32 /dev/urandom | shasum -a 256 | cut -c1-16);\
	sed -i "s/seed.*/seed=0x$${RNG}ull;/" seed.c;\

clean:
	@echo '--- Limpiando src ---'
	rm -f src/*.o
	rm -f src/*.d
	rm -f src/*.tsk
	rm -f src/*.tsko
	rm -f src/*.bin
	rm -f src/*.elf
	rm -f src/*.sym
	rm -f src/bootloader/multiboot2/*.o
	rm -f src/elf/*.o
	rm -f src/fs/*.o
	rm -f src/ktasks/*.o
	rm -f src/tareas/*.o
	rm -f src/utasks/*.o
	rm -f src/utasks/*.elf
	rm -f src/utasks/lib/*.o
	
	@echo '--- Limpiando $(TARGET_DIR) ---'
	rm -rf $(TARGET_DIR)/isodir
	rm -f $(TARGET_DIR)/$(TARGET_SYM)
	rm -f $(TARGET_DIR)/$(TARGET)
	rm -f $(TARGET_DIR)/*.tsko
	rm -f $(TARGET_DIR)/*.tsk
	rm -f $(TARGET_DIR)/tareas/*.d
	rm -f $(TARGET_DIR)/tareas/*.o
	rm -rf $(TARGET_DIR)/initramfs
	@echo ''
