/*
 * APE's malloc (plan9/malloc.c), changed for clang-built code:
 *
 * - blocks are 16-byte aligned, as the System V ABI and C++'s
 *   operator new promise (APE's were 8-byte aligned);
 * - posix_memalign, aligned_alloc and memalign: a larger
 *   alignment is cut out of a bigger block, with a header in front
 *   that points back to it, so free and realloc find the real one;
 * - malloc_usable_size.
 *
 * As before: one free list per power of two, never given back to
 * the system, a lock for processes sharing memory.
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include <lock.h>

enum
{
	MAGIC		= 0xbada110c,
	ALIGNMAGIC	= 0xa1167ed0,
	MAX2SIZE	= 32,
	CUTOFF		= 12,
	ALIGN		= 16,
};

typedef struct Bucket Bucket;
struct Bucket
{
	int	size;		/* log2 of the data size */
	int	magic;
	Bucket	*next;		/* free list; for ALIGNMAGIC the real block */
	char	data[];		/* at offset 16 */
};

typedef struct Arena Arena;
struct Arena
{
	Bucket	*btab[MAX2SIZE];
	Lock	lk;
};
static Arena arena;

#define nil		((void*)0)

extern	void	*sbrk(unsigned long);

static void*
morecore(size_t n)
{
	uintptr_t p;
	char *q;

	/* keep the break 16-byte aligned */
	p = (uintptr_t)sbrk(0);
	if(p & (ALIGN-1)){
		if(sbrk(ALIGN - (p & (ALIGN-1))) == (void*)-1)
			return nil;
	}
	q = sbrk(n);
	if(q == (void*)-1)
		return nil;
	return q;
}

void*
malloc(size_t size)
{
	uintptr_t next;
	int pow, n;
	Bucket *bp, *nbp;

	for(pow = 4; pow < MAX2SIZE; pow++) {
		if(size <= ((size_t)1<<pow))
			goto good;
	}
	errno = ENOMEM;
	return nil;
good:
	/* Allocate off this list */
	lock(&arena.lk);
	bp = arena.btab[pow];
	if(bp) {
		arena.btab[pow] = bp->next;
		unlock(&arena.lk);

		if(bp->magic != 0)
			abort();

		bp->magic = MAGIC;
		return bp->data;
	}

	size = sizeof(Bucket)+((size_t)1<<pow);	/* a multiple of 16 */

	if(pow < CUTOFF) {
		n = (CUTOFF-pow)+2;
		bp = morecore(size*n);
		if(bp == nil){
			unlock(&arena.lk);
			errno = ENOMEM;
			return nil;
		}

		next = (uintptr_t)bp+size;
		nbp = (Bucket*)next;
		arena.btab[pow] = nbp;
		for(n -= 2; n; n--) {
			next = (uintptr_t)nbp+size;
			nbp->next = (Bucket*)next;
			nbp->size = pow;
			nbp->magic = 0;
			nbp = nbp->next;
		}
		nbp->size = pow;
		nbp->magic = 0;
		nbp->next = nil;
	}
	else {
		bp = morecore(size);
		if(bp == nil){
			unlock(&arena.lk);
			errno = ENOMEM;
			return nil;
		}
	}
	unlock(&arena.lk);

	bp->size = pow;
	bp->magic = MAGIC;

	return bp->data;
}

static Bucket*
bucket(void *ptr)
{
	Bucket *bp;

	bp = (Bucket*)((uintptr_t)ptr - sizeof(Bucket));
	if(bp->magic == ALIGNMAGIC)
		bp = bp->next;
	if(bp->magic != MAGIC)
		abort();
	return bp;
}

void
free(void *ptr)
{
	Bucket *bp, **l;

	if(ptr == nil)
		return;

	bp = bucket(ptr);
	bp->magic = 0;
	l = &arena.btab[bp->size];
	lock(&arena.lk);
	bp->next = *l;
	*l = bp;
	unlock(&arena.lk);
}

size_t
malloc_usable_size(void *ptr)
{
	Bucket *bp;

	if(ptr == nil)
		return 0;
	bp = bucket(ptr);
	return ((size_t)1<<bp->size) - ((char*)ptr - bp->data);
}

void*
realloc(void *ptr, size_t n)
{
	void *new;
	size_t osize;

	if(ptr == nil)
		return malloc(n);

	/* enough space in this bucket */
	osize = malloc_usable_size(ptr);
	if(osize >= n)
		return ptr;

	new = malloc(n);
	if(new == nil)
		return nil;

	memmove(new, ptr, osize);
	free(ptr);

	return new;
}

void*
memalign(size_t align, size_t size)
{
	char *p;
	Bucket *bp, *ap;
	uintptr_t a;

	if(align <= ALIGN)
		return malloc(size);
	if(align & (align-1)){
		errno = EINVAL;
		return nil;
	}
	p = malloc(size + align + sizeof(Bucket));
	if(p == nil)
		return nil;
	bp = (Bucket*)(p - sizeof(Bucket));
	a = ((uintptr_t)p + sizeof(Bucket) + align-1) & ~(uintptr_t)(align-1);
	ap = (Bucket*)(a - sizeof(Bucket));
	ap->magic = ALIGNMAGIC;
	ap->next = bp;
	ap->size = 0;
	return (void*)a;
}

int
posix_memalign(void **pp, size_t align, size_t size)
{
	void *p;

	if(align < sizeof(void*) || (align & (align-1)))
		return EINVAL;
	p = memalign(align, size);
	if(p == nil)
		return ENOMEM;
	*pp = p;
	return 0;
}

void*
aligned_alloc(size_t align, size_t size)
{
	return memalign(align, size);
}
