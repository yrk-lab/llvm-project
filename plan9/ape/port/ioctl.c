/*
 * ioctl, which APE has in libbsd: FIONREAD as there; anything else,
 * such as a terminal's size, is not a terminal's.
 */
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <errno.h>

int
ioctl(int fd, unsigned long request, void *arg)
{
	struct stat d;

	if(request == FIONREAD){
		if(fstat(fd, &d) < 0){
			errno = EBADF;
			return -1;
		}
		*(long*)arg = d.st_size;
		return 0;
	}
	errno = ENOTTY;
	return -1;
}
