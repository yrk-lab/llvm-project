/* the C side of mix.cc, for 6c */
#include <u.h>
#include <libc.h>
#include "mix.h"

Part
mkpart(int id, char *name, double w)
{
	Part p;

	memset(&p, 0, sizeof p);
	p.id = id;
	p.on = id & 7;
	p.kind = 21;
	p.weight = w;
	p.in.tag = name[0];
	p.name = name;
	return p;
}

double
total(Part *p, int n)
{
	double t;

	for(t = 0; n > 0; n--, p++)
		t += p->weight * p->on;
	return t;
}

void
eachpart(Part *p, int n, void (*fn)(Part, void*), void *arg)
{
	while(n-- > 0)
		fn(*p++, arg);
}

int
partsize(void)
{
	return sizeof(Part);
}

int
callcxx(int n)
{
	return cxxadd(n, 1) * 2;
}
