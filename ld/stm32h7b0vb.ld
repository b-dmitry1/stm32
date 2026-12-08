MEMORY
{
	rom (rx)  : ORIGIN = 0x08000000, LENGTH = 128K
	ram (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
	axi (rwx) : ORIGIN = 0x24000000, LENGTH = 1024K
}

SECTIONS
{
	.axi_ram (NOLOAD) :
	{
		. = ALIGN(4);
		*(.axi_ram)
		*(.axi_ram*)
		. = ALIGN(4);
	} > axi

	.text :
	{
		KEEP(*(.isr_vector .isr_vector.*))
		*(.text .text.* .gnu.linkonce.t.*)
		*(.glue_7t)
		*(.glue_7)
		*(.rodata .rodata* .gnu.linkonce.r.*)
		. = ALIGN(4);
	} > rom

	.ARM.extab :
	{
		*(.ARM.extab* .gnu.linkonce.armextab.*)
	} > rom

	.ARM.exidx :
	{
		__exidx_start = .;
		*(.ARM.exidx* .gnu.linkonce.armexidx.*)
		__exidx_end = .;
	} > rom

	.init_array :
	{
		. = ALIGN(4);
		PROVIDE_HIDDEN (__preinit_array_start = .);
		KEEP (*(.preinit_array*))
		PROVIDE_HIDDEN (__preinit_array_end = .);

		PROVIDE_HIDDEN (__init_array_start = .);
		KEEP (*(SORT_BY_INIT_PRIORITY(.init_array.*) SORT_BY_INIT_PRIORITY(.ctors.*)))
		KEEP (*(.init_array .ctors))
		PROVIDE_HIDDEN (__init_array_end = .);
		. = ALIGN(4);
	} > rom

	. = ALIGN(4);
	_etext = .;

	_sidata = LOADADDR(.data);

	.data :
	{
		. = ALIGN(4);
		PROVIDE (_sdata = .);
		*(.data .data.* .gnu.linkonce.d.*)
		. = ALIGN(4);
		PROVIDE (_edata = .);
	} > ram AT > rom

	.bss (NOLOAD) :
	{
		. = ALIGN(4);
		PROVIDE(_sbss = .);
		*(.bss .bss.* .gnu.linkonce.b.*)
		*(COMMON)
		. = ALIGN(4);
		PROVIDE(_ebss = .);
	} > ram

	.stack (NOLOAD) :
	{
		. = ALIGN(8);
		*(.stack .stack.*)
		. = ALIGN(8);
	} > ram

	.heap (NOLOAD) :
	{
		. = ALIGN(8);
		*(.heap .heap.*)
		. = ALIGN(8);
	} > ram

	. = ALIGN(4);
	_end = .;
}
