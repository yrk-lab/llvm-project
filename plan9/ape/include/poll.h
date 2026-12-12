#ifndef __POLL_H
#define __POLL_H
#pragma lib "/$M/lib/ape/libap.a"

/* poll over APE's select (port/poll.c) */
#define POLLIN		0x001
#define POLLPRI		0x002
#define POLLOUT		0x004
#define POLLERR		0x008
#define POLLHUP		0x010
#define POLLNVAL	0x020
#define POLLRDNORM	POLLIN
#define POLLWRNORM	POLLOUT

typedef unsigned int nfds_t;

struct pollfd {
	int	fd;
	short	events;
	short	revents;
};

#ifdef __cplusplus
extern "C" {
#endif

extern int poll(struct pollfd *, nfds_t, int);

#ifdef __cplusplus
}
#endif

#endif
