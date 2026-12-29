/*
 * pcs("aapcs"), for code called from assembly or a JIT, on arm64: such
 * code is made here at run time.  It fills the registers that ARM's
 * standard preserves, R28 among them, and calls back.
 */
#include <u.h>
#include <libc.h>

#define Aapcs	__attribute__((pcs("aapcs")))

int data = 41;
static int errors;

static void
check(char *what, vlong got, vlong want)
{
	if(got != want){
		print("%s: %lld, not %lld\n", what, got, want);
		errors++;
	}
}

/* 7c's convention, and uses data */
static vlong
twice(vlong a, double b)
{
	data++;
	return 2*a + b;
}

Aapcs vlong
callee(vlong a, double b, vlong c, int d, vlong e, vlong f, vlong g, vlong h, vlong i, vlong j)
{
	char buf[128];
	vlong r;

	snprint(buf, sizeof buf, "%lld %g %lld %d", a, b, c, d);
	check("callee's format", strcmp(buf, "1 2.5 3 4"), 0);
	check("callee's stack", e+f+g+h+i*100+j*1000, 5+6+7+8+900+10000);
	r = twice(a, b);
	return r + data;
}

Aapcs vlong
big(vlong a)
{
	char buf[40000];

	memset(buf, a, sizeof buf);
	return buf[39999] + twice(a, 0);
}

typedef Aapcs vlong (*Jit)(void*, void*, vlong*);

static u32int code[] = {
	0xa9ba7bfd,	/* stp x29, x30, [sp, #-96]! */
	0xa90153f3,	/* stp x19, x20, [sp, #16] */
	0xa9025bf5,	/* stp x21, x22, [sp, #32] */
	0xa90363f7,	/* stp x23, x24, [sp, #48] */
	0xa9046bf9,	/* stp x25, x26, [sp, #64] */
	0xa90573fb,	/* stp x27, x28, [sp, #80] */
	0xaa0203f3,	/* mov x19, x2: the results */
	0xaa0103f4,	/* mov x20, x1: big */
	0xd28000b9,	/* mov x25, #5 */
	0xd28000da,	/* mov x26, #6 */
	0xd28000fb,	/* mov x27, #7 */
	0xd280011c,	/* mov x28, #8 */
	0x9e670328,	/* fmov d8, x25 */
	0xaa0003e9,	/* mov x9, x0 */
	0xd10083ff,	/* sub sp, sp, #32 */
	0xd280012a,	/* mov x10, #9 */
	0xd280014b,	/* mov x11, #10 */
	0xa9002fea,	/* stp x10, x11, [sp] */
	0xd2800020,	/* mov x0, #1 */
	0x1e609000,	/* fmov d0, #2.5 */
	0xd2800061,	/* mov x1, #3 */
	0xd2800082,	/* mov x2, #4 */
	0xd28000a3,	/* mov x3, #5 */
	0xd28000c4,	/* mov x4, #6 */
	0xd28000e5,	/* mov x5, #7 */
	0xd2800106,	/* mov x6, #8 */
	0xd2800127,	/* mov x7, #9: i */
	0xd280014a,	/* mov x10, #10: j */
	0xf90003ea,	/* str x10, [sp] */
	0xd63f0120,	/* blr x9 */
	0xf9000260,	/* str x0, [x19] */
	0xd2800060,	/* mov x0, #3 */
	0xd63f0280,	/* blr x20 */
	0xf9000660,	/* str x0, [x19, #8] */
	0x9e660109,	/* fmov x9, d8 */
	0xa9012679,	/* stp x25, x9, [x19, #16] */
	0xa9026e7a,	/* stp x26, x27, [x19, #32] */
	0xf9001a7c,	/* str x28, [x19, #48] */
	0x910083ff,	/* add sp, sp, #32 */
	0xa94573fb,	/* ldp x27, x28, [sp, #80] */
	0xa9446bf9,	/* ldp x25, x26, [sp, #64] */
	0xa94363f7,	/* ldp x23, x24, [sp, #48] */
	0xa9425bf5,	/* ldp x21, x22, [sp, #32] */
	0xa94153f3,	/* ldp x19, x20, [sp, #16] */
	0xa8c67bfd,	/* ldp x29, x30, [sp], #96 */
	0xd65f03c0,	/* ret */
};

void
main(int argc, char **argv)
{
	USED(argc, argv);
	vlong r[7];
	Jit jit;

	jit = (Jit)malloc(sizeof code);
	memmove(jit, code, sizeof code);
	segflush(jit, sizeof code);
	memset(r, 0, sizeof r);
	jit(callee, big, r);
	check("callee", r[0], 4+42);
	check("big", r[1], 3+6);
	check("x25", r[2], 5);
	check("d8", r[3], 5);
	check("x26", r[4], 6);
	check("x27", r[5], 7);
	check("x28", r[6], 8);
	check("data", data, 43);
	print("aapcs %s\n", errors ? "failed" : "ok");
	exits(errors ? "failed" : nil);
}
