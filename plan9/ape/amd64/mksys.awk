# Make the APE system call stubs for amd64 from 9front's
# /sys/src/libc/9syscall/sys.h, as APE's syscall/genall does,
# but for the System V calling convention:
#
#	awk -f mksys.awk sys.h >sys.s
#
# The kernel reads the arguments from the stack, one 8-byte slot
# each above a return address, takes the call number in BP and
# keeps only SP, R14 and R15; so each stub saves the registers the
# System V convention wants kept, stores the six argument
# registers in a frame shaped like a Plan 9 call, and traps.
#
# As in APE, NAME becomes _NAME; SEEK, which on amd64 returns its
# result through a pointer, becomes __SEEK (see _seek.c); and
# NOTIFY becomes __NOTIFY, wrapped by notify.c so that the kernel's
# Plan 9 style call of the handler reaches a System V function.

/^#define[ \t]+[A-Z0-9]/ {
	name = $2
	nr = $3
	if(name == "SEEK")
		sym = "__SEEK"
	else if(name == "NOTIFY")
		sym = "__NOTIFY"
	else
		sym = "_" name
	print "\t.globl\t" sym
	print "\t.type\t" sym ",@function"
	print sym ":"
	print "\tpushq\t%rbx"
	print "\tpushq\t%rbp"
	print "\tpushq\t%r12"
	print "\tpushq\t%r13"
	print "\tsubq\t$56, %rsp"
	print "\tmovq\t%rdi, 8(%rsp)"
	print "\tmovq\t%rsi, 16(%rsp)"
	print "\tmovq\t%rdx, 24(%rsp)"
	print "\tmovq\t%rcx, 32(%rsp)"
	print "\tmovq\t%r8, 40(%rsp)"
	print "\tmovq\t%r9, 48(%rsp)"
	print "\tmovq\t$" nr ", %rbp"
	print "\tsyscall"
	print "\taddq\t$56, %rsp"
	print "\tpopq\t%r13"
	print "\tpopq\t%r12"
	print "\tpopq\t%rbp"
	print "\tpopq\t%rbx"
	print "\tret"
	print "\t.size\t" sym ", .-" sym
	print ""
}

END {
	print "\t.section\t.note.GNU-stack,\"\",@progbits"
}
