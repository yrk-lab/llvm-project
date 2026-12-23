/*
 * POSIX fcntl.h (rt/posix.c).  O_RDONLY, O_WRONLY and O_RDWR are
 * Plan 9's OREAD, OWRITE and ORDWR; the other flags are POSIX's.
 * The native open has Plan 9's flags: this one is __cxx_open,
 * named by an inline function rather than a macro, which would
 * rename fstream's open member as well.
 */
#ifndef __CXX_FCNTL_H
#define __CXX_FCNTL_H
#include <sys/types.h>

#define O_RDONLY	0
#define O_WRONLY	1
#define O_RDWR	2
#define O_ACCMODE	3
#define O_CREAT	0100
#define O_EXCL	0200
#define O_NOCTTY	0400
#define O_TRUNC	01000
#define O_APPEND	02000
#define O_NONBLOCK	04000
#define O_DIRECTORY	0200000
#define O_NOFOLLOW	0400000
#define O_CLOEXEC	02000000

/* openat and unlinkat; there is no AT_SYMLINK_NOFOLLOW */
#define AT_FDCWD	(-100)
#define AT_REMOVEDIR	0x200

/* not libc's: goken's Linux-hosted one has an openat */
#define openat	__cxx_openat

#ifdef __cplusplus
extern "C" {
#endif
int	__cxx_open(const char*, int, mode_t);
int	openat(int, const char*, int, ...);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
inline int
open(const char *name, int flags, mode_t mode = 0)
{
	return __cxx_open(name, flags, mode);
}
#else
/* C: zlib and liblzma, which pass the mode */
#define open	__cxx_open
#endif

#endif
