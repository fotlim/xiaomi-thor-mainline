/*
 * 头部 + 入口桩 + 内嵌 Image / DTB
 * 由 A4_build_payload.sh 用 -DIMG_FILE=\"...\" -DDTB_FILE=\"...\" 预处理
 */

	.section .text.head, "ax"
	.globl	_start
	.balign	64
_start:
	nop				/* code0: 和真 Image 一致 */
	b	loader_entry		/* code1 */
	.quad	0			/* text_offset = 0 */
	.quad	__blob_size		/* image_size = 整个载荷大小 */
	.quad	0xa			/* flags = 0xa（和真 Image 一致） */
	.quad	0			/* res2 */
	.quad	0			/* res3 */
	.quad	0			/* res4 */
	.long	0x644d5241		/* magic "ARM\x64" */
	.long	0			/* res5 */

loader_entry:
	msr	daifset, #0xf		/* 所有中断屏蔽 */
	/* 存档 ABL 传来的 x0（它原本要交给内核的 ROM DTB 地址） */
	adrp	x2, boot_dtb
	add	x2, x2, #:lo12:boot_dtb
	str	x0, [x2]
	adrp	x10, __stack_top
	add	x10, x10, #:lo12:__stack_top
	mov	sp, x10
	bl	loader_main		/* C 主体，不返回 */
1:	b	1b

	.section .data, "aw", %progbits
	.balign	8
	.globl	boot_dtb
boot_dtb:
	.quad	0

	.section .stack, "aw", %progbits
	.balign	16
	.globl	__stack_bottom
__stack_bottom:
	.space	0x8000
	.globl	__stack_top
__stack_top:

	.section .image, "a", %progbits
	.balign	4096
	.globl	__img_start
__img_start:
#ifdef IMG_FILE
	.incbin	IMG_FILE
#endif
	.globl	__img_end
__img_end:
	.balign	16

	.section .dtb, "a", %progbits
	.balign	4096
	.globl	__dtb_start
__dtb_start:
#ifdef DTB_FILE
	.incbin	DTB_FILE
#endif
	.globl	__dtb_end
__dtb_end:
	.balign	16

	.section .initrd, "a", %progbits
	.balign	4096
	.globl	__initrd_start
__initrd_start:
#ifdef INITRD_FILE
	.incbin	INITRD_FILE
#endif
	.globl	__initrd_end
__initrd_end:
	.balign	16