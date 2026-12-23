#include <u.h>
#include <libc.h>
#include "abi.h"

static int	bad;
static int	ntest;
static jmp_buf	env;
static int	gotnote;

static void
T(int ok)
{
	ntest++;
	if(ok)
		return;
	print("test %d failed\n", ntest);
	bad++;
}

static int
cb(int i, double d)
{
	return i*2 + (int)(d*4);
}

static void
notify1(void *u, char *msg)
{
	USED(u);
	if(strncmp(msg, "test", 4) == 0){
		gotnote++;
		noted(NCONT);
	}
	noted(NDFLT);
}

static int
cmp(void *a, void *b)
{
	return *(int*)a - *(int*)b;
}

static int
deep(int n, double x)
{
	if(n == 0)
		longjmp(env, 7);
	return deep(n-1, x*2) + (int)x;
}

void
main(int argc, char **argv)
{
	S1 a1;
	S3 a3;
	S8 a8, b8;
	S16 a16;
	S28 a28, b28;
	Mix m;
	Sub sb;
	U u1, u2;
	char buf[128], *p;
	int i, j, v[5];
	double d;

	T(argc == 3 && strcmp(argv[1], "x") == 0 && strcmp(argv[2], "y z") == 0);
	T(ichar(-1, -2, -3, -4LL) == -4321);
	T(iuchar(0xfe, 0xfffd, 0xfffffffc, 0xfffffffffffffffbULL));
	T(retschar(0x1ff) == -1);
	T(retuchar(0x1ff) == 0xff);
	T(retshort(0x1ffff) == -1);
	T(retushort(0x1ffff) == 0xffff);
	T(vfirst(1LL<<40, 1) == (1LL<<40) - 1);
	p = "hello";
	T(pfirst(p, 2) == p+2);
	T(dfirst(1.5, 4, 0.25) == 6.25);
	T(ffirst(2.5, 1.25) == 1.25);
	T(many(1, 2.5, 3, 0.5, 4, 5, 6.5, "A") == 1+5+9+2+20+30+45.5+520);

	a1.c = 5;
	T(s1(a1, 6) == 56);
	a3.c[0] = 1; a3.c[1] = 2; a3.c[2] = 3;
	T(s3(a3, 4) == 1234);
	a8.a = 1; a8.b = 2; b8.a = 3; b8.b = 4;
	T(s8(a8, b8) == 1234);
	a16.a = 7; a16.d = 0.5;
	T(s16(2, a16, 3) == 3270.5);
	for(i = 0; i < 7; i++)
		a28.a[i] = i+1;
	for(i = 5, j = 0; j < 7; j++)
		i = i*3 + a28.a[j];
	T(s28(a28, 5) == i);
	m.c = 9; m.s = -300; m.f = 1.5; m.d = 2.25; m.p = "q"; m.l = 123456;
	T(mix(m, &m) == 1);
	T(m.c == 9);
	sb.before = 1; sb.a = 2; sb.b = 3; sb.after = 4;
	T(sub(sb) == 1234);
	u1.d = 5.5; u2.v = 0x3ff0000000000000ULL;
	T(un(u1, u2) == 4.5);

	a1 = rets1(77);
	T(a1.c == 77);
	a8 = rets8(-5, 6);
	T(a8.a == -5 && a8.b == 6);
	T(rets8(8, 9).b == 9);
	a16 = rets16(1LL<<50, -0.125);
	T(a16.a == 1LL<<50 && a16.d == -0.125);
	b28 = rets28(a28, 3);
	T(b28.a[0] == 3 && b28.a[6] == 21 && a28.a[6] == 7);
	m = retmix(200, 1.25);
	T(m.c == 200 && m.s == -200 && m.f == 1.25 && m.d == 2.5);
	T(strcmp(m.p, "one") == 0 && m.l == -100000);

	T(sum(0) == 0);
	T(sum(5, 1, 2, 3, 4, 5) == 12345);
	a16.a = 100; a16.d = 0.5;
	T(dsum("dvfsSd", 1, 2LL, 0.25, "A", a16, 3) == 1+2+0.25+65+100.5+3);

	T(callback(cb, 5) == 40);
	T(tentative == 40);
	T(shared == 42);
	T(strcmp(table[2], "two") == 0);
	T(fns[0](21) == 42 && fns[1](21) == -21);

	/* the system's library, both ways */
	d = 3.25;
	snprint(buf, sizeof buf, "%d %s %.2f %lld %c %lux", -1, "str", d,
		1LL<<40, 'c', 0xbeefUL);
	T(strcmp(buf, "-1 str 3.25 1099511627776 c beef") == 0);
	v[0] = 3; v[1] = 1; v[2] = 5; v[3] = 2; v[4] = 4;
	qsort(v, 5, sizeof v[0], cmp);
	T(v[0] == 1 && v[1] == 2 && v[2] == 3 && v[3] == 4 && v[4] == 5);
	T(sqrt(2.25) == 1.5 && fabs(-2.0) == 2.0);

	i = setjmp(env);
	if(i == 0)
		deep(5, 1.0);
	T(i == 7);
	T(v[4] == 5 && d == 3.25);

	notify(notify1);
	postnote(PNPROC, getpid(), "test note");
	sleep(1);
	T(gotnote == 1);

	if(bad)
		exits("failed");
	print("all ok\n");
	exits(nil);
}
