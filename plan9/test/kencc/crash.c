/*
 * Faults two calls down, one of them the library's, for looking at with
 * acid: stk() should name inner:14, cmp:21, qsort and main:31.
 */
#include <u.h>
#include <libc.h>

int	*where;

int
inner(int n)
{
	print("%d\n", n);
	return *where + n;
}


int
cmp(void *a, void *b)
{
	return inner(*(int*)a) - *(int*)b;
}

void
main(void)
{
	int v[2];

	v[0] = 1;
	v[1] = 2;
	qsort(v, 2, sizeof v[0], cmp);
	exits(nil);
}
