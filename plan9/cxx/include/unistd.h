/*
 * POSIX unistd.h: what <filesystem> needs (rt/posix.c).  close and
 * access are the native ones (access's modes are POSIX's); the
 * native chdir leaves errno alone, so this one is __cxx_chdir.
 * Plan 9 has no links: link, symlink and readlink fail.
 */
#ifndef __CXX_UNISTD_H
#define __CXX_UNISTD_H
#include <sys/types.h>

#define _POSIX_VERSION	200809L
#define _POSIX_TIMERS	200809L	/* clock_gettime (rt/time.c) */
#define STDIN_FILENO	0
#define STDOUT_FILENO	1
#define STDERR_FILENO	2
#define F_OK	0
#define X_OK	1
#define W_OK	2
#define R_OK	4
#define _PC_LINK_MAX	0
#define _PC_NAME_MAX	3
#define _PC_PATH_MAX	4
#define _SC_NPROCESSORS_ONLN	84
#define _SC_PAGE_SIZE	30
#define _SC_PAGESIZE	30
#define _SC_PHYS_PAGES	85


#ifdef __cplusplus
extern "C" {
#endif
int	access(const char*, int);
long	sysconf(int);
int	isatty(int);
int	close(int);
int	chdir(const char*) __asm__("__cxx_chdir");
char*	getcwd(char*, size_t);
int	rmdir(const char*);
int	unlink(const char*);
int	unlinkat(int, const char*, int);
int	link(const char*, const char*);
int	symlink(const char*, const char*);
ssize_t	readlink(const char*, char*, size_t);
int	truncate(const char*, off_t);
int	ftruncate(int, off_t);
long	pathconf(const char*, int);
/* the native ones (zlib) */
long	read(int, void*, long);
long	write(int, const void*, long);
int	pipe(int*);
off_t	lseek(int, off_t, int) __asm__("seek");
#ifdef __cplusplus
}
#endif

#endif
