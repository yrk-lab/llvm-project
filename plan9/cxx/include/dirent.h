/*
 * POSIX dirent.h over dirread (rt/posix.c).  There are no "." and
 * ".." entries; d_type is DT_DIR or DT_REG.
 */
#ifndef __CXX_DIRENT_H
#define __CXX_DIRENT_H
#include <sys/types.h>

#define DT_UNKNOWN	0
#define DT_FIFO	1
#define DT_CHR	2
#define DT_DIR	4
#define DT_BLK	6
#define DT_REG	8
#define DT_LNK	10
#define DT_SOCK	12

#ifdef __cplusplus
extern "C" {
#endif
typedef struct DIR DIR;
struct dirent {
	ino_t	d_ino;
	unsigned char	d_type;
	char	d_name[256];
};
DIR*	opendir(const char*);
DIR*	fdopendir(int);
struct dirent*	readdir(DIR*);
int	closedir(DIR*);
#ifdef __cplusplus
}
#endif

#endif
