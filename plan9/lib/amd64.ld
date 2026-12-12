/*
 * ld.lld script for Plan 9 amd64 executables, turned into an
 * a.out(6) by elf2aout.  The a.out header (40 bytes) is mapped at
 * UTZERO 0x200000, so text starts at 0x200028, as with 6l; the
 * kernel puts data on the next 2 MB boundary after text, and bss
 * on the next page after data.
 */
ENTRY(_main)

PHDRS
{
	text PT_LOAD;
	data PT_LOAD;
}

SECTIONS
{
	. = 0x200028;
	.text : {
		*(.text.unlikely .text.*_unlikely .text.unlikely.*)
		*(.text.startup .text.startup.*)
		*(.text.hot .text.hot.*)
		*(.text .text.*)
	} :text
	.rodata : {
		*(.rodata .rodata.*)
	} :text
	.init_array : {
		PROVIDE_HIDDEN(__init_array_start = .);
		KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*) SORT_BY_INIT_PRIORITY(.ctors.*)))
		KEEP(*(.init_array .ctors))
		PROVIDE_HIDDEN(__init_array_end = .);
	} :text
	.fini_array : {
		PROVIDE_HIDDEN(__fini_array_start = .);
		KEEP(*(SORT_BY_INIT_PRIORITY(.fini_array.*) SORT_BY_INIT_PRIORITY(.dtors.*)))
		KEEP(*(.fini_array .dtors))
		PROVIDE_HIDDEN(__fini_array_end = .);
	} :text
	.eh_frame_hdr : { *(.eh_frame_hdr) } :text
	.eh_frame : {
		PROVIDE_HIDDEN(__eh_frame_start = .);
		KEEP(*(.eh_frame))
		PROVIDE_HIDDEN(__eh_frame_end = .);
	} :text
	.gcc_except_table : { *(.gcc_except_table .gcc_except_table.*) } :text
	etext = .;

	. = ALIGN(0x200000);
	.data : {
		*(.data .data.*)
		*(.got .got.plt)
	} :data
	edata = .;
	.bss : {
		*(.bss .bss.*)
		*(COMMON)
	} :data
	end = .;

	/DISCARD/ : {
		*(.note.GNU-stack)
		*(.interp .dynamic .dynsym .dynstr .hash .gnu.hash)
	}
}
