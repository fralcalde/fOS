ENTRY(_start)
_KERNEL_BASE_ = 0x1000;

SECTIONS {
  .text.start (_KERNEL_BASE_) : {
		*( .multiboot )
    src/bootloader/multiboot2/boot.o( .text )
  }


  .text : ALIGN(CONSTANT(MAXPAGESIZE)) {
		_TEXT_START_ = .;
		EXCLUDE_FILE(src/idle.o src/tareas/shell/ash.o) *(.text)
		_TEXT_END_ = .;
		}

  .data : ALIGN(CONSTANT(MAXPAGESIZE)) {
		_DATA_START_ = .;
			*(.data)
		_DATA_END_ = .;
  }

  .bss : ALIGN(CONSTANT(MAXPAGESIZE)) {
		_BSS_START_ = .;
				*(.bss)
		_BSS_END_ = .;
	}

	.rodata : ALIGN(CONSTANT(MAXPAGESIZE)) {
		*(.rodata*)
	}

	.text : ALIGN(CONSTANT(MAXPAGESIZE)) {
		task_idle_code_start = .;
		*idle.o( .text )
	}

}

OUTPUT_FORMAT(elf32-i386)

OUTPUT(fOS.elf)
