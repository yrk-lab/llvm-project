/*
 * The C++ ABI's exit-time destructors.  One list, run backwards by
 * an atexit handler registered on first use; a program has one
 * thread, so thread_local destructors join the same list.
 */
#include <stdlib.h>

typedef struct Dtor Dtor;
struct Dtor {
	Dtor	*next;
	void	(*fn)(void*);
	void	*arg;
};

static Dtor *dtors;
static int registered;

void *__dso_handle = &__dso_handle;

static void
rundtors(void)
{
	Dtor *d;

	while((d = dtors) != NULL){
		dtors = d->next;
		d->fn(d->arg);
		free(d);
	}
}

int
__cxa_atexit(void (*fn)(void*), void *arg, void *dso)
{
	Dtor *d;

	if(!registered){
		if(atexit(rundtors) != 0)
			return -1;
		registered = 1;
	}
	d = malloc(sizeof *d);
	if(d == NULL)
		return -1;
	d->fn = fn;
	d->arg = arg;
	d->next = dtors;
	dtors = d;
	return 0;
}

int
__cxa_thread_atexit_impl(void (*fn)(void*), void *arg, void *dso)
{
	return __cxa_atexit(fn, arg, dso);
}

/* libc++abi defines this only on Linux; elsewhere the C library does */
int
__cxa_thread_atexit(void (*fn)(void*), void *arg, void *dso)
{
	return __cxa_atexit(fn, arg, dso);
}
