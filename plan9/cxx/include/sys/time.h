/*
 * POSIX sys/time.h (rt/posix.c).  utimes sets only the
 * modification time: Plan 9 keeps the access time itself.
 */
#ifndef __CXX_SYS_TIME_H
#define __CXX_SYS_TIME_H
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif
struct timeval {
	time_t	tv_sec;
	suseconds_t	tv_usec;
};
int	gettimeofday(struct timeval*, void*);
int	utimes(const char*, const struct timeval*);
#ifdef __cplusplus
}
#endif

#endif
