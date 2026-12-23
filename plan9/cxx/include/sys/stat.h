/*
 * POSIX sys/stat.h over Plan 9's Dir (rt/posix.c).  The native libc
 * has stat and fstat with other types; these are __cxx_stat and
 * __cxx_fstat.
 * Plan 9 has no symbolic links (lstat is stat), and owners are
 * names, not numbers (st_uid and st_gid are 0).
 */
#ifndef __CXX_SYS_STAT_H
#define __CXX_SYS_STAT_H
#include <sys/types.h>
#include <time.h>

#define S_IFMT	0170000
#define S_IFSOCK	0140000
#define S_IFLNK	0120000
#define S_IFREG	0100000
#define S_IFBLK	0060000
#define S_IFDIR	0040000
#define S_IFCHR	0020000
#define S_IFIFO	0010000
#define S_ISUID	04000
#define S_ISGID	02000
#define S_ISVTX	01000
#define S_IRWXU	0700
#define S_IRUSR	0400
#define S_IWUSR	0200
#define S_IXUSR	0100
#define S_IRWXG	070
#define S_IRGRP	040
#define S_IWGRP	020
#define S_IXGRP	010
#define S_IRWXO	07
#define S_IROTH	04
#define S_IWOTH	02
#define S_IXOTH	01
#define S_ISREG(m)	(((m)&S_IFMT) == S_IFREG)
#define S_ISDIR(m)	(((m)&S_IFMT) == S_IFDIR)
#define S_ISCHR(m)	(((m)&S_IFMT) == S_IFCHR)
#define S_ISBLK(m)	(((m)&S_IFMT) == S_IFBLK)
#define S_ISFIFO(m)	(((m)&S_IFMT) == S_IFIFO)
#define S_ISLNK(m)	(((m)&S_IFMT) == S_IFLNK)
#define S_ISSOCK(m)	(((m)&S_IFMT) == S_IFSOCK)

#define st_atime	st_atim.tv_sec
#define st_mtime	st_mtim.tv_sec
#define st_ctime	st_ctim.tv_sec

#ifdef __cplusplus
extern "C" {
#endif
struct stat {
	dev_t	st_dev;
	ino_t	st_ino;
	dev_t	st_rdev;
	off_t	st_size;
	blkcnt_t	st_blocks;
	struct timespec	st_atim;
	struct timespec	st_mtim;
	struct timespec	st_ctim;
	mode_t	st_mode;
	nlink_t	st_nlink;
	uid_t	st_uid;
	gid_t	st_gid;
	blksize_t	st_blksize;
};
__CXX_OVER int	stat(const char*, struct stat*) __asm__("__cxx_stat");
int	lstat(const char*, struct stat*);
__CXX_OVER int	fstat(int, struct stat*) __asm__("__cxx_fstat");
int	mkdir(const char*, mode_t);
int	chmod(const char*, mode_t);
int	fchmod(int, mode_t);
#ifdef __cplusplus
}
#endif

#endif
