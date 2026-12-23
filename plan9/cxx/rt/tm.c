/*
 * Seconds since the epoch to Tm, in UTC or the local zone: 9front's
 * tmtime and tzload, 64-bit.  rt/tm9legacy.c is the 4th edition's.
 */
#include <u.h>
#include <libc.h>

Tm*
__cxx_tm(Tm *p, vlong t, int local)
{
	static Tzone *tz;
	static int loaded;

	if(local && !loaded){
		loaded = 1;
		tz = tzload("local");
	}
	return tmtime(p, t, local ? tz : nil);
}
