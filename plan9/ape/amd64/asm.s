/*
 * The small assembly routines of APE's amd64 directory, for clang
 * and the System V convention: setjmp and longjmp keep the
 * callee-saved registers; tas, _cycles.
 *
 * jmp_buf (see include/ape/setjmp.h):
 *	0 sp  8 pc  16 rbx  24 rbp  32 r12  40 r13  48 r14  56 r15
 * sigjmp_buf: 0 savemask  8 saved blocked set  16 jmp_buf
 */
	.text

	.globl	setjmp
	.type	setjmp,@function
setjmp:
	leaq	8(%rsp), %rax
	movq	%rax, 0(%rdi)
	movq	(%rsp), %rax
	movq	%rax, 8(%rdi)
	movq	%rbx, 16(%rdi)
	movq	%rbp, 24(%rdi)
	movq	%r12, 32(%rdi)
	movq	%r13, 40(%rdi)
	movq	%r14, 48(%rdi)
	movq	%r15, 56(%rdi)
	xorl	%eax, %eax
	ret
	.size	setjmp, .-setjmp

	.globl	longjmp
	.type	longjmp,@function
longjmp:
	movl	%esi, %eax
	testl	%eax, %eax
	jne	1f
	movl	$1, %eax	/* longjmp(j, 0) returns 1 */
1:
	movq	16(%rdi), %rbx
	movq	24(%rdi), %rbp
	movq	32(%rdi), %r12
	movq	40(%rdi), %r13
	movq	48(%rdi), %r14
	movq	56(%rdi), %r15
	movq	0(%rdi), %rsp
	jmp	*8(%rdi)
	.size	longjmp, .-longjmp

	.globl	sigsetjmp
	.type	sigsetjmp,@function
sigsetjmp:
	movslq	%esi, %rsi
	movq	%rsi, 0(%rdi)
	movl	_psigblocked(%rip), %eax	/* sigset_t is a 32-bit long */
	movq	%rax, 8(%rdi)
	addq	$16, %rdi
	jmp	setjmp
	.size	sigsetjmp, .-sigsetjmp

	.globl	tas
	.type	tas,@function
tas:
	movl	$0xdeadead, %eax
	xchgl	%eax, (%rdi)
	ret
	.size	tas, .-tas

	.globl	_cycles
	.type	_cycles,@function
_cycles:
	rdtsc
	movl	%eax, 0(%rdi)
	movl	%edx, 4(%rdi)
	ret
	.size	_cycles, .-_cycles

	.section	.note.GNU-stack,"",@progbits
