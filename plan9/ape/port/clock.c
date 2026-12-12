/*
 * clock_gettime for APE, from the kernel's nsec(2) clock.  The
 * monotonic clock is the same clock: 9front's nsec does not go back
 * unless the time is set.  The CPU time clocks use times(2).
 */
#include <time.h>
#include <errno.h>
#include <sys/times.h>

extern long long _NSEC(void);

int
clock_gettime(clockid_t id, struct timespec *ts)
{
	long long ns;
	struct tms t;

	switch(id){
	case CLOCK_REALTIME:
	case CLOCK_MONOTONIC:
		ns = _NSEC();
		break;
	case CLOCK_PROCESS_CPUTIME_ID:
	case CLOCK_THREAD_CPUTIME_ID:
		times(&t);
		ns = (long long)(t.tms_utime + t.tms_stime) * (1000000000LL / CLOCKS_PER_SEC);
		break;
	default:
		errno = EINVAL;
		return -1;
	}
	ts->tv_sec = ns / 1000000000LL;
	ts->tv_nsec = ns % 1000000000LL;
	return 0;
}

int
clock_getres(clockid_t id, struct timespec *ts)
{
	ts->tv_sec = 0;
	ts->tv_nsec = id == CLOCK_REALTIME || id == CLOCK_MONOTONIC ? 1 : 1000000;
	return 0;
}
