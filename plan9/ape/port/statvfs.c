#include <sys/types.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <string.h>

static int
fill(struct stat *s, struct statvfs *v)
{
	memset(v, 0, sizeof *v);
	v->f_bsize = 8192;
	v->f_frsize = 8192;
	v->f_fsid = s->st_dev;
	v->f_namemax = 255;
	v->f_flags = MNT_LOCAL;
	return 0;
}

int
statvfs(const char *path, struct statvfs *v)
{
	struct stat s;

	if(stat(path, &s) < 0)
		return -1;
	return fill(&s, v);
}

int
fstatvfs(int fd, struct statvfs *v)
{
	struct stat s;

	if(fstat(fd, &s) < 0)
		return -1;
	return fill(&s, v);
}
