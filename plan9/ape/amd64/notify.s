/*
 * Plan 9 entries for note handling (see notetramp.c): the kernel
 * calls these with Ureg* at 8(SP) and the note at 16(SP), SP only
 * 8-byte aligned; they never return (the C side ends in noted).
 */
	.text

	.globl	_notifyentry
	.type	_notifyentry,@function
_notifyentry:
	movq	8(%rsp), %rdi
	movq	16(%rsp), %rsi
	andq	$-16, %rsp
	call	*_notifyfn(%rip)
	hlt
	.size	_notifyentry, .-_notifyentry

	.globl	_notecontentry
	.type	_notecontentry,@function
_notecontentry:
	movq	8(%rsp), %rdi
	movq	16(%rsp), %rsi
	andq	$-16, %rsp
	call	_notecont
	hlt
	.size	_notecontentry, .-_notecontentry

	.section	.note.GNU-stack,"",@progbits
