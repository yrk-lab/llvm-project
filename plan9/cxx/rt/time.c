/*
 * ISO C time.h over the native libc.  time_t is 64 bits and
 * struct tm is ISO's.  libc already has time, gmtime, localtime,
 * asctime and ctime with Plan 9's types (long, Tm*), so the ISO
 * ones are here as __cxx_time etc., for include/time.h to name;
 * clock, difftime, mktime, strftime and timespec_get are ISO's.
 * Tm in UTC or the local zone comes from rt/tm$SYS.c.
 */
#include <u.h>
#include <libc.h>

typedef struct Timespec Timespec;

/* include/time.h */
struct tm
{
	int	tm_sec;
	int	tm_min;
	int	tm_hour;
	int	tm_mday;
	int	tm_mon;
	int	tm_year;
	int	tm_wday;
	int	tm_yday;
	int	tm_isdst;
};

struct Timespec
{
	vlong	tv_sec;
	long	tv_nsec;
};

enum
{
	TIMEUTC	= 1,		/* TIME_UTC */
	Clockhz	= 1000,		/* CLOCKS_PER_SEC */
};

static char *wday[] = {
	"Sunday", "Monday", "Tuesday", "Wednesday",
	"Thursday", "Friday", "Saturday",
};

static char *month[] = {
	"January", "February", "March", "April", "May", "June", "July",
	"August", "September", "October", "November", "December",
};

extern Tm *__cxx_tm(Tm*, vlong, int);	/* rt/tm$SYS.c */

static void
fromtm(struct tm *t, Tm *p)
{
	t->tm_sec = p->sec;
	t->tm_min = p->min;
	t->tm_hour = p->hour;
	t->tm_mday = p->mday;
	t->tm_mon = p->mon;
	t->tm_year = p->year;	/* since 1900 in Tm too */
	t->tm_wday = p->wday;
	t->tm_yday = p->yday;
	t->tm_isdst = 0;
}

/* days from 1970-01-01 to y-m-d, m in 1..12 (proleptic Gregorian) */
static vlong
days(vlong y, int m, int d)
{
	vlong era, yoe, doy, doe;

	if(m <= 2)
		y--;
	era = (y >= 0 ? y : y-399) / 400;
	yoe = y - era*400;
	doy = (153*(m > 2 ? m-3 : m+9) + 2)/5 + d-1;
	doe = yoe*365 + yoe/4 - yoe/100 + doy;
	return era*146097 + doe - 719468;
}

long
clock(void)
{
	return cputime() * Clockhz;
}

double
difftime(vlong a, vlong b)
{
	return a - b;
}

vlong
mktime(struct tm *t)
{
	vlong y, s, u;
	int mon;
	Tm p;

	mon = t->tm_mon;
	y = (vlong)t->tm_year + 1900 + mon/12;
	mon %= 12;
	if(mon < 0){
		mon += 12;
		y--;
	}
	s = days(y, mon+1, 1) + t->tm_mday - 1;
	s = s*86400 + (vlong)t->tm_hour*3600 + (vlong)t->tm_min*60 + t->tm_sec;
	/* s is local; the zone's offset depends on the time */
	__cxx_tm(&p, s, 1);
	u = s - p.tzoff;
	__cxx_tm(&p, u, 1);
	if(s - p.tzoff != u){
		u = s - p.tzoff;
		__cxx_tm(&p, u, 1);
	}
	fromtm(t, &p);
	return u;
}

int
timespec_get(Timespec *ts, int base)
{
	vlong ns;

	if(base != TIMEUTC)
		return 0;
	ns = nsec();
	ts->tv_sec = ns / 1000000000;
	ts->tv_nsec = ns % 1000000000;
	return base;
}

vlong
__cxx_time(vlong *tp)
{
	vlong t;

	t = nsec() / 1000000000;
	if(tp != nil)
		*tp = t;
	return t;
}

struct tm*
__cxx_gmtime(vlong *tp)
{
	static struct tm t;
	Tm p;

	__cxx_tm(&p, *tp, 0);
	fromtm(&t, &p);
	return &t;
}

struct tm*
__cxx_localtime(vlong *tp)
{
	static struct tm t;
	Tm p;

	__cxx_tm(&p, *tp, 1);
	fromtm(&t, &p);
	return &t;
}

char*
__cxx_asctime(struct tm *t)
{
	static char buf[64];

	snprint(buf, sizeof buf, "%.3s %.3s%3d %02d:%02d:%02d %d\n",
		wday[(uint)t->tm_wday % 7], month[(uint)t->tm_mon % 12],
		t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec, t->tm_year+1900);
	return buf;
}

char*
__cxx_ctime(vlong *tp)
{
	return __cxx_asctime(__cxx_localtime(tp));
}

/*
 * strftime for the "C" locale: a b c d e j m p y A B C D F H I M
 * R S T U W u w x X Y n t %; z and Z are empty, E and O ignored.
 */
static int
ftime(char *s, char *e, char *fmt, struct tm *t)
{
	char *p, buf[64];
	int c, h, n;

	p = s;
	for(; *fmt != 0; fmt++){
		if(*fmt != '%'){
			if(p >= e)
				return -1;
			*p++ = *fmt;
			continue;
		}
		c = *++fmt;
		if(c == 'E' || c == 'O')
			c = *++fmt;
		buf[0] = 0;
		switch(c){
		case 0:
			fmt--;
			break;
		case 'a':
			snprint(buf, sizeof buf, "%.3s", wday[(uint)t->tm_wday % 7]);
			break;
		case 'A':
			snprint(buf, sizeof buf, "%s", wday[(uint)t->tm_wday % 7]);
			break;
		case 'b':
		case 'h':
			snprint(buf, sizeof buf, "%.3s", month[(uint)t->tm_mon % 12]);
			break;
		case 'B':
			snprint(buf, sizeof buf, "%s", month[(uint)t->tm_mon % 12]);
			break;
		case 'c':
			n = ftime(buf, buf+sizeof buf - 1, "%a %b %e %H:%M:%S %Y", t);
			buf[n < 0 ? 0 : n] = 0;
			break;
		case 'C':
			snprint(buf, sizeof buf, "%02d", (t->tm_year+1900)/100);
			break;
		case 'd':
			snprint(buf, sizeof buf, "%02d", t->tm_mday);
			break;
		case 'D':
		case 'x':
			snprint(buf, sizeof buf, "%02d/%02d/%02d", t->tm_mon+1, t->tm_mday, (t->tm_year+1900)%100);
			break;
		case 'e':
			snprint(buf, sizeof buf, "%2d", t->tm_mday);
			break;
		case 'F':
			snprint(buf, sizeof buf, "%d-%02d-%02d", t->tm_year+1900, t->tm_mon+1, t->tm_mday);
			break;
		case 'H':
			snprint(buf, sizeof buf, "%02d", t->tm_hour);
			break;
		case 'I':
			h = t->tm_hour % 12;
			snprint(buf, sizeof buf, "%02d", h == 0 ? 12 : h);
			break;
		case 'j':
			snprint(buf, sizeof buf, "%03d", t->tm_yday+1);
			break;
		case 'm':
			snprint(buf, sizeof buf, "%02d", t->tm_mon+1);
			break;
		case 'M':
			snprint(buf, sizeof buf, "%02d", t->tm_min);
			break;
		case 'n':
			strcpy(buf, "\n");
			break;
		case 'p':
			strcpy(buf, t->tm_hour < 12 ? "AM" : "PM");
			break;
		case 'R':
			snprint(buf, sizeof buf, "%02d:%02d", t->tm_hour, t->tm_min);
			break;
		case 'S':
			snprint(buf, sizeof buf, "%02d", t->tm_sec);
			break;
		case 't':
			strcpy(buf, "\t");
			break;
		case 'T':
		case 'X':
			snprint(buf, sizeof buf, "%02d:%02d:%02d", t->tm_hour, t->tm_min, t->tm_sec);
			break;
		case 'u':
			snprint(buf, sizeof buf, "%d", t->tm_wday == 0 ? 7 : t->tm_wday);
			break;
		case 'U':
			snprint(buf, sizeof buf, "%02d", (t->tm_yday + 7 - t->tm_wday) / 7);
			break;
		case 'W':
			snprint(buf, sizeof buf, "%02d", (t->tm_yday + 7 - (t->tm_wday+6)%7) / 7);
			break;
		case 'w':
			snprint(buf, sizeof buf, "%d", t->tm_wday);
			break;
		case 'y':
			snprint(buf, sizeof buf, "%02d", (t->tm_year+1900)%100);
			break;
		case 'Y':
			snprint(buf, sizeof buf, "%d", t->tm_year+1900);
			break;
		case 'z':
		case 'Z':
			break;		/* the zone is not in a struct tm */
		case '%':
			strcpy(buf, "%");
			break;
		default:
			snprint(buf, sizeof buf, "%%%c", c);
			break;
		}
		n = strlen(buf);
		if(p+n > e)
			return -1;
		memmove(p, buf, n);
		p += n;
	}
	return p - s;
}

usize
strftime(char *s, usize max, char *fmt, struct tm *t)
{
	int n;

	if(max == 0)
		return 0;
	n = ftime(s, s+max-1, fmt, t);
	if(n < 0)
		return 0;
	s[n] = 0;
	return n;
}

/* include/time.h's POSIX clocks: realtime and monotonic are both nsec */
int
clock_gettime(int, Timespec *ts)
{
	vlong ns;

	ns = nsec();
	ts->tv_sec = ns / 1000000000;
	ts->tv_nsec = ns % 1000000000;
	return 0;
}

int
nanosleep(Timespec *ts, Timespec *rem)
{
	vlong ms;

	ms = ts->tv_sec*1000 + (ts->tv_nsec + 999999) / 1000000;
	if(ms > 0)
		sleep(ms);
	if(rem != nil){
		rem->tv_sec = 0;
		rem->tv_nsec = 0;
	}
	return 0;
}
