#include <stddef.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/select.h>
#include <poll.h>
#include <errno.h>

int
poll(struct pollfd *fds, nfds_t n, int timeout)
{
	fd_set r, w;
	struct timeval tv, *tp;
	nfds_t i;
	int max, k;

	FD_ZERO(&r);
	FD_ZERO(&w);
	max = -1;
	for(i = 0; i < n; i++){
		fds[i].revents = 0;
		if(fds[i].fd < 0)
			continue;
		if(fds[i].fd >= FD_SETSIZE){
			errno = EINVAL;
			return -1;
		}
		if(fds[i].events & POLLIN)
			FD_SET(fds[i].fd, &r);
		if(fds[i].events & POLLOUT)
			FD_SET(fds[i].fd, &w);
		if(fds[i].fd > max)
			max = fds[i].fd;
	}
	tp = NULL;
	if(timeout >= 0){
		tv.tv_sec = timeout / 1000;
		tv.tv_usec = timeout % 1000 * 1000;
		tp = &tv;
	}
	if(select(max+1, &r, &w, NULL, tp) < 0)
		return -1;
	k = 0;
	for(i = 0; i < n; i++){
		if(fds[i].fd < 0)
			continue;
		if(FD_ISSET(fds[i].fd, &r))
			fds[i].revents |= POLLIN;
		if(FD_ISSET(fds[i].fd, &w))
			fds[i].revents |= POLLOUT;
		if(fds[i].revents)
			k++;
	}
	return k;
}
