/*
 * POSIX functions APE lacks that compilers and linkers call.  Where
 * Plan 9 has no such thing (symbolic links, resource limits, sessions)
 * they answer as a system without it would.
 */
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/resource.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pwd.h>
#include <signal.h>
#include <time.h>
#include <utime.h>
#include <sys/time.h>
#include "lib.h"
#include "sys9.h"
#include "dir.h"

/* no symbolic links: lstat is stat */
int
lstat(const char *path, struct stat *s)
{
	return stat(path, s);
}

int
symlink(const char *target, const char *path)
{
	errno = EPERM;
	return -1;
}

ssize_t
readlink(const char *path, char *buf, size_t n)
{
	struct stat s;

	if(stat(path, &s) == 0)
		errno = EINVAL;	/* exists, but is not a link */
	return -1;
}

/*
 * realpath: make the path absolute and drop . and .. lexically, then
 * check that it exists.  Plan 9 has no links, so that is the answer
 * (a bind can make two names for a file; neither is more real).
 */
char *
realpath(const char *path, char *resolved)
{
	char *buf, *out, *p, *q;
	size_t n;
	struct stat s;

	if(path == NULL || *path == '\0'){
		errno = path == NULL ? EINVAL : ENOENT;
		return NULL;
	}
	buf = malloc(2*PATH_MAX + 2);
	if(buf == NULL){
		errno = ENOMEM;
		return NULL;
	}
	if(path[0] == '/')
		buf[0] = '\0';
	else if(getcwd(buf, PATH_MAX) == NULL){
		free(buf);
		return NULL;
	}
	n = strlen(buf);
	if(n + strlen(path) + 2 > 2*PATH_MAX){
		free(buf);
		errno = ENAMETOOLONG;
		return NULL;
	}
	buf[n] = '/';
	strcpy(buf+n+1, path);

	/* rewrite in place: out never passes p */
	out = buf;
	for(p = buf; *p != '\0'; p = q){
		while(*p == '/')
			p++;
		for(q = p; *q != '\0' && *q != '/'; q++)
			;
		if(q == p)
			break;
		if(q-p == 1 && p[0] == '.')
			continue;
		if(q-p == 2 && p[0] == '.' && p[1] == '.'){
			while(out > buf && *--out != '/')
				;
			continue;
		}
		*out++ = '/';
		memmove(out, p, q-p);
		out += q-p;
	}
	if(out == buf)
		*out++ = '/';
	*out = '\0';
	if(strlen(buf) >= PATH_MAX){
		free(buf);
		errno = ENAMETOOLONG;
		return NULL;
	}
	if(stat(buf, &s) < 0){
		free(buf);
		return NULL;
	}
	if(resolved == NULL)
		return buf;
	strcpy(resolved, buf);
	free(buf);
	return resolved;
}

int
fchown(int fd, uid_t uid, gid_t gid)
{
	errno = EPERM;
	return -1;
}

int
usleep(unsigned int us)
{
	struct timespec ts;

	ts.tv_sec = us / 1000000;
	ts.tv_nsec = (long)(us % 1000000) * 1000;
	return nanosleep(&ts, NULL);
}

pid_t
getsid(pid_t pid)
{
	return getpgrp();
}

int
getpagesize(void)
{
	return 4096;
}

/* Plan 9's random device is a true source, and fast enough */
int
getentropy(void *buf, size_t n)
{
	int fd;
	ssize_t r;
	size_t done;

	if(n > 256){
		errno = EIO;
		return -1;
	}
	fd = open("/dev/random", O_RDONLY);
	if(fd < 0)
		return -1;
	for(done = 0; done < n; done += r){
		r = read(fd, (char*)buf + done, n - done);
		if(r <= 0){
			close(fd);
			errno = EIO;
			return -1;
		}
	}
	close(fd);
	return 0;
}

char *
strsignal(int sig)
{
	extern char *_sigstring(int);	/* port/signal.c */

	return _sigstring(sig);
}

int
getrlimit(int res, struct rlimit *r)
{
	r->rlim_cur = RLIM_INFINITY;
	r->rlim_max = RLIM_INFINITY;
	return 0;
}

int
setrlimit(int res, const struct rlimit *r)
{
	return 0;
}

/* one process's getpwnam copied out into the caller's buffer */
static int
pwcopy(struct passwd *p, struct passwd *pw, char *buf, size_t n, struct passwd **res)
{
	char *f[4], **d[4];
	size_t len[4], need;
	int i;

	*res = NULL;
	if(p == NULL)
		return 0;	/* not found: 0, with *res nil */
	f[0] = p->pw_name; d[0] = &pw->pw_name;
	f[1] = p->pw_passwd; d[1] = &pw->pw_passwd;
	f[2] = p->pw_dir; d[2] = &pw->pw_dir;
	f[3] = p->pw_shell; d[3] = &pw->pw_shell;
	need = 0;
	for(i = 0; i < 4; i++){
		len[i] = f[i] ? strlen(f[i]) + 1 : 0;
		need += len[i];
	}
	if(need > n)
		return ERANGE;
	*pw = *p;
	pw->pw_gecos = NULL;
	for(i = 0; i < 4; i++){
		if(f[i] == NULL){
			*d[i] = NULL;
			continue;
		}
		memcpy(buf, f[i], len[i]);
		*d[i] = buf;
		buf += len[i];
	}
	*res = pw;
	return 0;
}

int
getpwnam_r(const char *name, struct passwd *pw, char *buf, size_t n, struct passwd **res)
{
	return pwcopy(getpwnam(name), pw, buf, n, res);
}

int
getpwuid_r(uid_t uid, struct passwd *pw, char *buf, size_t n, struct passwd **res)
{
	return pwcopy(getpwuid(uid), pw, buf, n, res);
}

int
utimes(const char *path, const struct timeval tv[2])
{
	struct utimbuf u;

	if(tv == NULL)
		return utime(path, NULL);
	u.actime = tv[0].tv_sec;
	u.modtime = tv[1].tv_sec;
	return utime(path, &u);
}

int
truncate(const char *path, off_t len)
{
	int fd, r;

	fd = open(path, O_WRONLY);
	if(fd < 0)
		return -1;
	r = ftruncate(fd, len);
	close(fd);
	return r;
}

/* /dev/sysname, as APE's libbsd has it */
int
gethostname(char *name, size_t len)
{
	char buf[128];
	int fd, n;

	if(len == 0)
		return 0;
	fd = open("/dev/sysname", O_RDONLY);
	if(fd < 0)
		return -1;
	n = read(fd, buf, sizeof buf - 1);
	close(fd);
	if(n <= 0)
		return -1;
	buf[n] = 0;
	strncpy(name, buf, len);
	name[len-1] = 0;
	return 0;
}
