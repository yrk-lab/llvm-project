/*
 * Process entry for clang-built APE programs on amd64.
 *
 * The kernel enters _main with the Tos pointer in AX, argc at
 * 0(SP) and argv[0] at 8(SP); SP is only 8-byte aligned.  Save
 * _tos, align the stack for System V and call _callmain(argc,
 * argv), which never returns.
 */
	.text
	.globl	_main
	.type	_main,@function
_main:
	movq	%rax, _tos(%rip)
	movq	(%rsp), %rdi
	leaq	8(%rsp), %rsi
	andq	$-16, %rsp
	xorl	%ebp, %ebp
	call	_callmain
	hlt
	.size	_main, .-_main

	.bss
	.globl	_tos
	.p2align	3
_tos:
	.zero	8

	.section	.note.GNU-stack,"",@progbits
