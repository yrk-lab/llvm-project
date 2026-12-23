/*
 * POSIX file system calls for include/fcntl.h, unistd.h, dirent.h,
 * sys/stat.h, sys/time.h, sys/statvfs.h and sys/sendfile.h: what
 * libc++'s <filesystem> uses, over dirstat, dirwstat, dirread,
 * create and remove.  Errors set errno from the error string.  Plan 9 has no
 * symbolic or hard links, owners are names and file servers do not
 * tell their size: lstat is stat, link and symlink fail, st_uid and
 * st_gid are 0, statvfs fails.  The native libc has open, stat,
 * fstat and chdir with other types, and remove, and rt/stdio.c
 * rename, without errno: those here are __cxx_open etc., which the
 * headers name.
 */
#include <u.h>
#include <libc.h>

typedef struct Timespec Timespec;
typedef struct Timeval Timeval;
typedef struct Stat Stat;
typedef struct Dirent Dirent;
typedef struct Dirstream Dirstream;

extern int	*__errno(void);
extern int	rename(char*, char*);	/* rt/stdio.c */

enum
{
	/* include/errno.h */
	EPERM		= 1,
	ENOENT		= 2,
	EIO		= 5,
	EBADF		= 9,
	ENOMEM		= 12,
	EACCES		= 13,
	EBUSY		= 16,
	EEXIST		= 17,
	EXDEV		= 18,
	ENOTDIR		= 20,
	EISDIR		= 21,
	EINVAL		= 22,
	ENOSPC		= 28,
	EROFS		= 30,
	ENAMETOOLONG	= 36,
	ENOSYS		= 38,
	ENOTEMPTY	= 39,

	/* include/fcntl.h */
	O_ACCMODE	= 3,		/* O_RDONLY etc. are OREAD etc. */
	O_CREAT		= 0100,
	O_EXCL		= 0200,
	O_TRUNC		= 01000,
	O_APPEND	= 02000,
	O_DIRECTORY	= 0200000,
	O_CLOEXEC	= 02000000,
	AT_FDCWD	= -100,
	AT_REMOVEDIR	= 0x200,

	/* include/sys/stat.h, dirent.h, unistd.h */
	S_IFDIR		= 0040000,
	S_IFREG		= 0100000,
	DT_DIR		= 4,
	DT_REG		= 8,
	PC_LINK_MAX	= 0,
	PC_NAME_MAX	= 3,
	PC_PATH_MAX	= 4,

	Pathmax		= 4096,		/* _PC_PATH_MAX */
	Namemax		= 256,		/* sizeof d_name */
};

/* include/time.h */
struct Timespec
{
	vlong	tv_sec;
	long	tv_nsec;
};

/* include/sys/time.h */
struct Timeval
{
	vlong	tv_sec;
	long	tv_usec;
};

/* include/sys/stat.h */
struct Stat
{
	uvlong	st_dev;
	uvlong	st_ino;
	uvlong	st_rdev;
	vlong	st_size;
	vlong	st_blocks;
	Timespec	st_atim;
	Timespec	st_mtim;
	Timespec	st_ctim;
	uint	st_mode;
	uint	st_nlink;
	uint	st_uid;
	uint	st_gid;
	long	st_blksize;
};

/* include/dirent.h */
struct Dirent
{
	uvlong	d_ino;
	uchar	d_type;
	char	d_name[Namemax];
};

/* DIR */
struct Dirstream
{
	int	fd;
	Dir	*ents;
	long	n;
	long	i;
	Dirent	ent;
};

static int
seterr(int e)
{
	*__errno() = e;
	return -1;
}

/*
 * errno from the error string: 9front's, or the host's under goken's
 * Linux-hosted libc, which leaves it empty when a file does not exist.
 */
static void
seterrno(void)
{
	char e[ERRMAX];
	int n;

	rerrstr(e, sizeof e);
	if(e[0] == 0 || strstr(e, "not exist") != nil || strstr(e, "No such file") != nil
	|| strstr(e, "not found") != nil)
		n = ENOENT;
	else if(strstr(e, "not empty") != nil)
		n = ENOTEMPTY;
	else if(strstr(e, "exist") != nil)
		n = EEXIST;
	else if(strstr(e, "not a directory") != nil || strstr(e, "Not a directory") != nil)
		n = ENOTDIR;
	else if(strstr(e, "is a directory") != nil || strstr(e, "Is a directory") != nil)
		n = EISDIR;
	else if(strstr(e, "permission denied") != nil || strstr(e, "Permission denied") != nil)
		n = EACCES;
	else if(strstr(e, "in use") != nil)
		n = EBUSY;
	else if(strstr(e, "too long") != nil)
		n = ENAMETOOLONG;
	else if(strstr(e, "read only") != nil || strstr(e, "read-only") != nil)
		n = EROFS;
	else if(strstr(e, "fd out of range") != nil || strstr(e, "bad fd") != nil)
		n = EBADF;
	else if(strstr(e, "full") != nil)
		n = ENOSPC;
	else
		n = EIO;
	*__errno() = n;
}

/* the native calls take "" for "." */
static int
nopath(char *name)
{
	if(name == nil || name[0] == 0){
		seterr(ENOENT);
		return 1;
	}
	return 0;
}

/* name, relative to the directory open on fd: openat, unlinkat */
static char*
atpath(int fd, char *name, char *buf, int n)
{
	int l;

	if(fd == AT_FDCWD || name[0] == '/')
		return name;
	if(fd2path(fd, buf, n) < 0){
		seterr(EBADF);
		return nil;
	}
	l = strlen(buf);
	if(l + 1 + strlen(name) >= n){
		seterr(ENAMETOOLONG);
		return nil;
	}
	buf[l++] = '/';
	strcpy(buf+l, name);
	return buf;
}

int
__cxx_open(char *name, int flags, uint mode)
{
	int fd, m;
	Dir *d;

	if(nopath(name))
		return -1;
	m = flags & O_ACCMODE;
	if(m == O_ACCMODE)
		return seterr(EINVAL);
	if(flags & O_TRUNC)
		m |= OTRUNC;
	if(flags & O_CLOEXEC)
		m |= OCEXEC;
	fd = -1;
	if(flags & O_CREAT){
		d = dirstat(name);
		if(d != nil){
			free(d);
			if(flags & O_EXCL)
				return seterr(EEXIST);
		}else{
			/* create truncates a file that exists, so only when it does not */
			fd = create(name, m | (flags&O_EXCL ? OEXCL : 0), mode & 0777);
			if(fd < 0){
				seterrno();
				return -1;
			}
		}
	}
	if(fd < 0 && (fd = open(name, m)) < 0){
		seterrno();
		return -1;
	}
	if(flags & O_DIRECTORY){
		d = dirfstat(fd);
		if(d == nil || (d->mode & DMDIR) == 0){
			free(d);
			close(fd);
			return seterr(ENOTDIR);
		}
		free(d);
	}
	if(flags & O_APPEND)
		seek(fd, 0, 2);
	return fd;
}

int
__cxx_openat(int dfd, char *name, int flags, ...)
{
	char buf[Pathmax];
	va_list arg;
	uint mode;

	mode = 0;
	if(flags & O_CREAT){
		va_start(arg, flags);
		mode = va_arg(arg, uint);
		va_end(arg);
	}
	name = atpath(dfd, name, buf, sizeof buf);
	if(name == nil)
		return -1;
	return __cxx_open(name, flags, mode);
}

static void
dirtostat(Dir *d, Stat *st)
{
	memset(st, 0, sizeof *st);
	st->st_dev = (uvlong)d->type<<32 | d->dev;
	st->st_ino = d->qid.path;
	st->st_mode = d->mode & 0777;
	if(d->mode & DMDIR)
		st->st_mode |= S_IFDIR;
	else
		st->st_mode |= S_IFREG;
	st->st_nlink = 1;
	st->st_size = d->length;
	st->st_blksize = 8192;
	st->st_blocks = (d->length + 511) / 512;
	st->st_atim.tv_sec = d->atime;
	st->st_mtim.tv_sec = d->mtime;
	st->st_ctim.tv_sec = d->mtime;
}

int
__cxx_stat(char *name, Stat *st)
{
	Dir *d;

	if(nopath(name))
		return -1;
	d = dirstat(name);
	if(d == nil){
		seterrno();
		return -1;
	}
	dirtostat(d, st);
	free(d);
	return 0;
}

int
lstat(char *name, Stat *st)
{
	return __cxx_stat(name, st);
}

int
__cxx_fstat(int fd, Stat *st)
{
	Dir *d;

	d = dirfstat(fd);
	if(d == nil){
		seterrno();
		return -1;
	}
	dirtostat(d, st);
	free(d);
	return 0;
}

int
mkdir(char *name, uint mode)
{
	Dir *d;
	int fd;

	if(nopath(name))
		return -1;
	d = dirstat(name);
	if(d != nil){
		free(d);
		return seterr(EEXIST);
	}
	fd = create(name, OREAD, DMDIR | (mode & 0777));
	if(fd < 0){
		seterrno();
		return -1;
	}
	close(fd);
	return 0;
}

/* the permission bits of d's file, the rest of its mode kept */
static void
permdir(Dir *n, Dir *d, uint mode)
{
	nulldir(n);
	n->mode = (d->mode & ~0777) | (mode & 0777);
}

int
chmod(char *name, uint mode)
{
	Dir *d, n;
	int r;

	if(nopath(name))
		return -1;
	d = dirstat(name);
	if(d == nil){
		seterrno();
		return -1;
	}
	permdir(&n, d, mode);
	free(d);
	r = dirwstat(name, &n);
	if(r < 0)
		seterrno();
	return r;
}

int
fchmod(int fd, uint mode)
{
	Dir *d, n;
	int r;

	d = dirfstat(fd);
	if(d == nil){
		seterrno();
		return -1;
	}
	permdir(&n, d, mode);
	free(d);
	r = dirfwstat(fd, &n);
	if(r < 0)
		seterrno();
	return r;
}

int
truncate(char *name, vlong len)
{
	Dir n;

	if(nopath(name))
		return -1;
	if(len < 0)
		return seterr(EINVAL);
	nulldir(&n);
	n.length = len;
	if(dirwstat(name, &n) < 0){
		seterrno();
		return -1;
	}
	return 0;
}

int
ftruncate(int fd, vlong len)
{
	Dir n;

	if(len < 0)
		return seterr(EINVAL);
	nulldir(&n);
	n.length = len;
	if(dirfwstat(fd, &n) < 0){
		seterrno();
		return -1;
	}
	return 0;
}

/*
 * After a failed remove, goken's empty error string says nothing:
 * the file's state does (gone, or a directory, so not empty).
 */
int
__cxx_remove(char *name)
{
	char e[ERRMAX];
	Dir *d;

	if(nopath(name))
		return -1;
	if(remove(name) == 0)
		return 0;
	rerrstr(e, sizeof e);
	if(e[0] != 0){
		seterrno();
		return -1;
	}
	d = dirstat(name);
	if(d == nil)
		return seterr(ENOENT);
	seterr(d->mode & DMDIR ? ENOTEMPTY : EACCES);
	free(d);
	return -1;
}

int
unlink(char *name)
{
	Dir *d;

	if(nopath(name))
		return -1;
	d = dirstat(name);
	if(d == nil){
		seterrno();
		return -1;
	}
	if(d->mode & DMDIR){
		free(d);
		return seterr(EPERM);
	}
	free(d);
	return __cxx_remove(name);
}

int
rmdir(char *name)
{
	Dir *d;

	if(nopath(name))
		return -1;
	d = dirstat(name);
	if(d == nil){
		seterrno();
		return -1;
	}
	if((d->mode & DMDIR) == 0){
		free(d);
		return seterr(ENOTDIR);
	}
	free(d);
	return __cxx_remove(name);
}

int
unlinkat(int dfd, char *name, int flags)
{
	char buf[Pathmax];

	name = atpath(dfd, name, buf, sizeof buf);
	if(name == nil)
		return -1;
	if(flags & AT_REMOVEDIR)
		return rmdir(name);
	return unlink(name);
}

/* rt/stdio.c's rename replaces an existing file, as ISO C's */
int
__cxx_rename(char *old, char *new)
{
	if(nopath(old) || nopath(new))
		return -1;
	if(rename(old, new) < 0){
		seterrno();
		return -1;
	}
	return 0;
}

int
link(char*, char*)
{
	return seterr(EPERM);
}

int
symlink(char*, char*)
{
	return seterr(EPERM);
}

/* nothing is a symbolic link */
intptr
readlink(char *name, char*, usize)
{
	Dir *d;

	if(nopath(name))
		return -1;
	d = dirstat(name);
	if(d == nil){
		seterrno();
		return -1;
	}
	free(d);
	return seterr(EINVAL);
}

/* with a nil buf, a buffer from malloc, as glibc's */
char*
getcwd(char *buf, usize size)
{
	char *s;

	s = buf;
	if(s == nil){
		if(size == 0)
			size = Pathmax;
		s = malloc(size);
		if(s == nil){
			seterr(ENOMEM);
			return nil;
		}
	}else if(size == 0){
		seterr(EINVAL);
		return nil;
	}
	if(getwd(s, size) == nil){
		seterrno();
		if(buf == nil)
			free(s);
		return nil;
	}
	return s;
}

int
__cxx_chdir(char *name)
{
	if(nopath(name))
		return -1;
	if(chdir(name) < 0){
		seterrno();
		return -1;
	}
	return 0;
}

/* no symbolic links: the clean absolute name of a file that exists */
char*
realpath(char *name, char *resolved)
{
	char buf[Pathmax];
	Dir *d;
	int l;

	if(nopath(name))
		return nil;
	if(name[0] == '/'){
		if(strlen(name) >= sizeof buf){
			seterr(ENAMETOOLONG);
			return nil;
		}
		strcpy(buf, name);
	}else{
		if(getwd(buf, sizeof buf) == nil){
			seterrno();
			return nil;
		}
		l = strlen(buf);
		if(l + 1 + strlen(name) >= sizeof buf){
			seterr(ENAMETOOLONG);
			return nil;
		}
		buf[l++] = '/';
		strcpy(buf+l, name);
	}
	cleanname(buf);
	d = dirstat(buf);
	if(d == nil){
		seterrno();
		return nil;
	}
	free(d);
	if(resolved == nil){
		resolved = strdup(buf);
		if(resolved == nil)
			seterr(ENOMEM);
		return resolved;
	}
	return strcpy(resolved, buf);
}

long
pathconf(char*, int name)
{
	switch(name){
	case PC_LINK_MAX:
		return 1;
	case PC_NAME_MAX:
		return Namemax-1;
	case PC_PATH_MAX:
		return Pathmax;
	}
	return seterr(EINVAL);
}

Dirstream*
fdopendir(int fd)
{
	Dirstream *dp;
	Dir *d;

	d = dirfstat(fd);
	if(d == nil){
		seterrno();
		return nil;
	}
	if((d->mode & DMDIR) == 0){
		free(d);
		seterr(ENOTDIR);
		return nil;
	}
	free(d);
	dp = mallocz(sizeof *dp, 1);
	if(dp == nil){
		seterr(ENOMEM);
		return nil;
	}
	dp->fd = fd;
	return dp;
}

Dirstream*
opendir(char *name)
{
	Dirstream *dp;
	int fd;

	if(nopath(name))
		return nil;
	fd = open(name, OREAD);
	if(fd < 0){
		seterrno();
		return nil;
	}
	dp = fdopendir(fd);
	if(dp == nil)
		close(fd);
	return dp;
}

/* the end of the directory is nil with errno unchanged */
Dirent*
readdir(Dirstream *dp)
{
	Dir *d;

	if(dp->i >= dp->n){
		free(dp->ents);
		dp->ents = nil;
		dp->i = 0;
		dp->n = dirread(dp->fd, &dp->ents);
		if(dp->n < 0)
			seterrno();
		if(dp->n <= 0){
			dp->n = 0;
			return nil;
		}
	}
	d = &dp->ents[dp->i++];
	if(strlen(d->name) >= sizeof dp->ent.d_name){
		seterr(ENAMETOOLONG);
		return nil;
	}
	dp->ent.d_ino = d->qid.path;
	dp->ent.d_type = d->mode & DMDIR ? DT_DIR : DT_REG;
	strcpy(dp->ent.d_name, d->name);
	return &dp->ent;
}

int
closedir(Dirstream *dp)
{
	int r;

	r = close(dp->fd);
	free(dp->ents);
	free(dp);
	if(r < 0)
		seterrno();
	return r;
}

/* include/sys/sendfile.h: copy n bytes, from *off if off is not nil */
intptr
sendfile(int out, int in, vlong *off, usize n)
{
	char buf[8192];
	long m, w;
	intptr tot;

	tot = 0;
	while(n > 0){
		m = n < sizeof buf ? n : sizeof buf;
		if(off != nil)
			m = pread(in, buf, m, *off);
		else
			m = read(in, buf, m);
		if(m < 0){
			seterrno();
			return tot > 0 ? tot : -1;
		}
		if(m == 0)
			break;
		w = write(out, buf, m);
		if(w > 0){
			tot += w;
			n -= w;
			if(off != nil)
				*off += w;
		}
		if(w != m){
			if(w < 0 && tot == 0){
				seterrno();
				return -1;
			}
			break;
		}
	}
	return tot;
}

int
statvfs(char*, void*)
{
	return seterr(ENOSYS);
}

int
gettimeofday(Timeval *tv, void*)
{
	vlong ns;

	ns = nsec();
	tv->tv_sec = ns / 1000000000LL;
	tv->tv_usec = ns % 1000000000LL / 1000;
	return 0;
}

/* only the modification time: a file server keeps the access time */
int
utimes(char *name, Timeval *tv)
{
	Dir n;

	if(nopath(name))
		return -1;
	nulldir(&n);
	if(tv != nil)
		n.mtime = tv[1].tv_sec;
	else
		n.mtime = nsec() / 1000000000LL;
	if(dirwstat(name, &n) < 0){
		seterrno();
		return -1;
	}
	return 0;
}

/* stdlib.h: create the file that name, ending in XXXXXX, names once those are replaced */
int
mkstemp(char *name)
{
	static ulong n;
	char *x;
	int i, fd, len;
	ulong v;

	len = strlen(name);
	if(len < 6 || strcmp(name+len-6, "XXXXXX") != 0){
		seterr(EINVAL);
		return -1;
	}
	x = name+len-6;
	for(i = 0; i < 100; i++){
		v = getpid()*7919 + n++*104729 + nsec();
		snprint(x, 7, "%.6lux", v & 0xFFFFFF);
		fd = create(name, ORDWR|OEXCL, 0600);
		if(fd >= 0)
			return fd;
	}
	seterrno();
	return -1;
}

/* unistd.h: whether fd is a console */
int
isatty(int fd)
{
	char buf[64];
	int n;

	if(fd2path(fd, buf, sizeof buf) < 0)
		return 0;
	n = strlen(buf);
	return n >= 4 && strcmp(buf+n-4, "cons") == 0;
}
