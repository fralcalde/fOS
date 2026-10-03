ENTRY(.text.main)

SECTIONS {
	. = 0x8010000;

	.text :
	{
		*(.text.main);
		*(.text*);
	}

  .rodata : { *(.rodata) }
  .data : { *(.data) }
  .bss : { *(.bss) }
}

