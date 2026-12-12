#ifndef __SYS_STATVFS_H
#define __SYS_STATVFS_H
#pragma lib "/$M/lib/ape/libap.a"

/*
 * Plan 9 file servers do not report their size or free space to a
 * client; statvfs fills in a block size and leaves the counts at 0,
 * with f_fsid the file's device type and number.
 */
typedef unsigned long long fsblkcnt_t;
typedef unsigned long long fsfilcnt_t;

struct statvfs {
	unsigned long	f_bsize;
	unsigned long	f_frsize;
	fsblkcnt_t	f_blocks;
	fsblkcnt_t	f_bfree;
	fsblkcnt_t	f_bavail;
	fsfilcnt_t	f_files;
	fsfilcnt_t	f_ffree;
	fsfilcnt_t	f_favail;
	unsigned long	f_fsid;
	unsigned long	f_flag;
	unsigned long	f_flags;	/* BSD's name, with MNT_LOCAL */
	unsigned long	f_namemax;
};

#define ST_RDONLY	1
#define ST_NOSUID	2
#define MNT_LOCAL	0x1000	/* always set: LLVM may map the files */

#ifdef __cplusplus
extern "C" {
#endif

extern int statvfs(const char *, struct statvfs *);
extern int fstatvfs(int, struct statvfs *);

#ifdef __cplusplus
}
#endif

#endif
