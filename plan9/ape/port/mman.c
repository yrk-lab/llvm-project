/*
 * mmap emulation: see sys/mman.h.  Each mapping is malloc'd memory,
 * page aligned, remembered in a list so that munmap can find the
 * file a shared writable mapping must go back to.
 */
#include <sys/types.h>
#include <sys/mman.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

enum { Pagesize = 4096 };

typedef struct Map Map;
struct Map {
	Map	*next;
	char	*addr;
	size_t	len;
	int	fd;	/* dup of the file, -1 if none to write back */
	off_t	off;
};

static Map *maps;

static Map *
findmap(void *addr)
{
	Map *m;

	for(m = maps; m != NULL; m = m->next)
		if((char*)addr >= m->addr && (char*)addr < m->addr + m->len)
			return m;
	return NULL;
}

static int
writeback(Map *m, char *p, size_t n)
{
	size_t done;
	ssize_t r;

	for(done = 0; done < n; done += r){
		r = pwrite(m->fd, p + done, n - done, m->off + (p - m->addr) + done);
		if(r <= 0)
			return -1;
	}
	return 0;
}

void *
mmap(void *addr, size_t len, int prot, int flags, int fd, off_t off)
{
	Map *m;
	char *p;
	size_t done;
	ssize_t r;

	if(len == 0 || (flags & MAP_FIXED) != 0){
		errno = EINVAL;
		return MAP_FAILED;
	}
	m = malloc(sizeof *m);
	p = aligned_alloc(Pagesize, (len + Pagesize-1) & ~(size_t)(Pagesize-1));
	if(m == NULL || p == NULL){
		free(m);
		free(p);
		errno = ENOMEM;
		return MAP_FAILED;
	}
	memset(p, 0, len);
	m->addr = p;
	m->len = len;
	m->fd = -1;
	m->off = off;
	if((flags & MAP_ANONYMOUS) == 0){
		for(done = 0; done < len; done += r){
			r = pread(fd, p + done, len - done, off + done);
			if(r < 0){
				free(p);
				free(m);
				return MAP_FAILED;
			}
			if(r == 0)
				break;	/* past the end reads as zeros */
		}
		if((flags & MAP_SHARED) != 0 && (prot & PROT_WRITE) != 0){
			m->fd = dup(fd);
			if(m->fd < 0){
				free(p);
				free(m);
				return MAP_FAILED;
			}
		}
	}
	m->next = maps;
	maps = m;
	return p;
}

int
msync(void *addr, size_t len, int flags)
{
	Map *m;
	size_t n;

	m = findmap(addr);
	if(m == NULL){
		errno = ENOMEM;
		return -1;
	}
	if(m->fd < 0)
		return 0;
	n = m->addr + m->len - (char*)addr;
	if(len < n)
		n = len;
	return writeback(m, addr, n);
}

/* only whole mappings are unmapped; that is all LLVM does */
int
munmap(void *addr, size_t len)
{
	Map **l, *m;
	int r;

	for(l = &maps; (m = *l) != NULL; l = &m->next)
		if(m->addr == addr)
			break;
	if(m == NULL){
		errno = EINVAL;
		return -1;
	}
	r = 0;
	if(m->fd >= 0){
		r = writeback(m, m->addr, m->len);
		close(m->fd);
	}
	*l = m->next;
	free(m->addr);
	free(m);
	return r;
}

int
mprotect(void *addr, size_t len, int prot)
{
	return 0;
}

int
madvise(void *addr, size_t len, int advice)
{
	return 0;
}

int
posix_madvise(void *addr, size_t len, int advice)
{
	return 0;
}

int
mlock(const void *addr, size_t len)
{
	return 0;
}

int
munlock(const void *addr, size_t len)
{
	return 0;
}
