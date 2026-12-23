/* 6c's side of except.cc: functions that exceptions pass through */
#include <u.h>
#include <libc.h>

int
cthrough(int (*fn)(int), int n)
{
	int a[10], i;

	for(i = 0; i < nelem(a); i++)
		a[i] = n + i;
	return fn(a[5]) + a[9];
}
