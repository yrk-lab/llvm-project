/* POSIX pread and pwrite: Plan 9's own system calls */
#include <errno.h>
#include <unistd.h>
#include "lib.h"
#include "sys9.h"

ssize_t
pread(int fd, void *buf, size_t n, off_t off)
{
	long r;

	if(off < 0){
		errno = EINVAL;
		return -1;
	}
	r = _PREAD(fd, buf, n, off);
	if(r < 0)
		_syserrno();
	return r;
}

ssize_t
pwrite(int fd, const void *buf, size_t n, off_t off)
{
	long r;

	if(off < 0){
		errno = EINVAL;
		return -1;
	}
	r = _PWRITE(fd, (void*)buf, n, off);
	if(r < 0)
		_syserrno();
	return r;
}
