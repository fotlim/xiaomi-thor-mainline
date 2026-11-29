OUTPUT_ARCH(aarch64)
ENTRY(_start)
SECTIONS
{
	. = 0;

	.text.head : { KEEP(*(.text.head)) }
	.text      : { *(.text*) }
	.rodata    : { *(.rodata*) }
	.data      : { *(.data*) *(.bss*) *(COMMON) }

	. = ALIGN(16);
	.stack : { KEEP(*(.stack)) }

	. = ALIGN(4096);
	.image : { KEEP(*(.image)) }

	. = ALIGN(4096);
	.dtb : { KEEP(*(.dtb)) }

	. = ALIGN(4096);
	.initrd : { KEEP(*(.initrd)) }

	. = ALIGN(16);
	__blob_size = .;

	/DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}