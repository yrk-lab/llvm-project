/*
 * Linux's sendfile, a copy loop in rt/posix.c.  libc++'s copy_file
 * takes it when this header exists; otherwise it uses fstream,
 * which needs the localization this libc++ is built without.
 */
#ifndef __CXX_SYS_SENDFILE_H
#define __CXX_SYS_SENDFILE_H
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif
ssize_t	sendfile(int, int, off_t*, size_t);
#ifdef __cplusplus
}
#endif

#endif
