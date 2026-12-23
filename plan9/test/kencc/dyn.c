/*
 * clang only: frames of a size known at run time, around calls to code
 * that saves no registers (the library is built by 6c).
 */
#include <u.h>
#include <libc.h>

static int
vla(int n, char *tag, double x)
{
	int a[n], i, t;
	char buf[64];

	for(i = 0; i < n; i++)
		a[i] = i*n;
	snprint(buf, sizeof buf, "%s %d %g", tag, n, x);
	t = strlen(buf);
	for(i = 0; i < n; i++)
		t += a[i];
	return t;
}

static int
alloc(int n, char *s)
{
	char *p, *q;
	int i, t;

	t = 0;
	q = nil;
	for(i = 1; i <= n; i++){
		p = __builtin_alloca(i*16);
		memset(p, 'a'+i, i*16);
		p[i*16-1] = 0;
		t += strlen(p) + strlen(s);
		if(q != nil && q[0] != 'a'+i-1)
			return -1;
		q = p;
	}
	return t;
}

void
main(void)
{
	int r1, r2;

	r1 = vla(10, "tag", 0.5);
	r2 = alloc(5, "xyz");
	if(r1 != 10 + 450 || r2 != 16*15 - 5 + 15){
		print("vla %d alloc %d\n", r1, r2);
		exits("failed");
	}
	print("dyn ok\n");
	exits(nil);
}
