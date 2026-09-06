# I stopped using catedra's Makefile since I wanted to try compiling and
# linking the kernel myself.
# Also protocols like multiboot2 do everything required to get to protected
# mode and then we take the wheel.
# It was fun launching from the "diskette" but no more.
#
# Also maybe use a crosscompiler?

BOOT_OBJ=src/bootloader/multiboot2/boot.o src/bootloader/multiboot2/multiboot2.o
SRC_OBJ=kernel.o gdt.o screen.o idt.o isr.o pic.o keyboard.o mmu.o tss.o \
				sched.o tasks.o bitmap.o terminal.o string.o stdio.o arith64.o \
				spinlock.o errno.o syscalls.o idle.o vfs.o fs/ustar.o modules.o \
				tasks/ktask_test.o fs/ramfs.o tasks/utask_test.o
TASK_OBJ=src/tasks/utask_test.o #src/shell/ash.o
OBJ=$(SRC_OBJ:%=src/%) #$(TASK_OBJ:%=src/tareas/%)

TARGET=fOS.elf
TARGET_BIN=fOS.bin
TARGET_DIR=build
TARGET_SYM=fOS.sym
CROSSCOMP=crosscompiler/i386/bin

CFLAGS=-Wall -Wextra -pedantic -std=c99 -Og -ggdb \
  -m32 -march=i386 -ffreestanding -fno-pie -fno-zero-initialized-in-bss \
	-fno-stack-protector
CC=$(CROSSCOMP)/i386-unknown-elf-cc

NASM=nasm
NASMFLAGS=-felf32 -g -F DWARF

OBJCOPY=objcopy
NM=$(CROSSCOMP)/i386-unknown-elf-nm

# Linkage
LINKERSCRIPT=src/bootloader/multiboot2/linker.ld
MAXPAGESIZE=0x1000
LDFLAGS=-z max-page-size=$(MAXPAGESIZE) -T $(LINKERSCRIPT)
LD=$(CROSSCOMP)/i386-unknown-elf-ld

# QEMU
PIDFILE=/tmp/qemu.pid
QEMU_ARGS=-s -S -daemonize -pidfile $(PIDFILE) -machine pc

QUIET = @

.PHONY=clean all image tasks

all:  clean tasks image

src/tasks/%.o: src/tasks/%.c
	$(CC) $(CFLAGS) -c $< -o $@

utasks: $(TASK_OBJ)
	echo 'Tasks - Compile into statically linked ELF32s...'
	echo $(TASK_OBJ)
	#$(CC) $(CFLAGS) -c $< -o $@


%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.asm
	$(NASM) $(NASMFLAGS) $< -o $@

fOS.elf: $(BOOT_OBJ) $(OBJ)
	$(LD) $(LDFLAGS) $(BOOT_OBJ) $(OBJ) -o $(TARGET_DIR)/$(TARGET)

fOS.bin: fOS.elf initramfs.tar utasks
	echo 'Creating bootable image'
	echo 'Preparing GRUB'
	mkdir -p $(TARGET_DIR)/isodir/boot/grub
	cp src/bootloader/multiboot2/grub.cfg $(TARGET_DIR)/isodir/boot/grub/grub.cfg
	echo 'Moving kernel into image'
	cp $(TARGET_DIR)/fOS.elf $(TARGET_DIR)/isodir/boot/fOS.elf
	grub-mkrescue -o $(TARGET_DIR)/$(TARGET_BIN) $(TARGET_DIR)/isodir/

fOS: qemu
	$(OBJCOPY) --only-keep-debug $(TARGET_DIR)/$(TARGET) $(TARGET_DIR)/$(TARGET_SYM)
	$(OBJCOPY) --strip-debug $(TARGET_DIR)/$(TARGET)
	qemu-system-i386 $(QEMU_ARGS) -cdrom $(TARGET_DIR)/$(TARGET_BIN)
	gdb $(TARGET_DIR)/$(TARGET) -ex "source src/orga2.py" \
		-ex "target remote localhost:1234" \
		-ex "set disassembly-flavor intel" \
		-ex "symbol-file $(TARGET_DIR)/$(TARGET_SYM)"

catedra:
	make --directory=src/ gdb

initramfs.tar:
	mkdir -p $(TARGET_DIR)/isodir
	echo 'Moving task ELF32s into image'
	cp src/tasks/*.o initramfs/
	tar --format=ustar --verbose --create --file $(TARGET_DIR)/isodir/$@ initramfs/*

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
	
	@echo '--- Limpiando $(TARGET_DIR) ---'
	rm -rf $(TARGET_DIR)/isodir
	rm -f $(TARGET_DIR)/$(TARGET_SYM)
	rm -f $(TARGET_DIR)/$(TARGET)

	rm -f $(TARGET_DIR)/*.tsko
	rm -f $(TARGET_DIR)/*.tsk
	rm -f $(TARGET_DIR)/tareas/*.d
	rm -f $(TARGET_DIR)/tareas/*.o
	@echo ''

qemu: clean fOS.bin
	@if [ -f $(PIDFILE) ]; then \
	    echo "Cerrando proceso QEMU anterior con PID: $$(cat $(PIDFILE))."; \
	    kill -9 $$(cat $(PIDFILE)) && rm -f $(PIDFILE); \
	fi

