/*
 * Destructors of static objects (Itanium C++ ABI).  They have a list of
 * their own, as libc's atexit has room for 33 functions; it runs from
 * one of those, so also when a program ends by exits.
 */
#include <u.h>
#include <libc.h>

typedef struct Dtor Dtor;
struct Dtor
{
	void	(*fn)(void*);
	void	*arg;
	void	*dso;
	Dtor	*next;
};

void	*__dso_handle;

static Dtor	*dtors;
static Lock	lk;

static void
rundtors(void)
{
	Dtor *d;

	for(;;){
		lock(&lk);
		d = dtors;
		if(d != nil)
			dtors = d->next;
		unlock(&lk);
		if(d == nil)
			break;
		d->fn(d->arg);
		free(d);
	}
}

int
__cxa_atexit(void (*fn)(void*), void *arg, void *dso)
{
	static int registered;
	Dtor *d;

	d = malloc(sizeof *d);
	if(d == nil)
		return -1;
	d->fn = fn;
	d->arg = arg;
	d->dso = dso;
	lock(&lk);
	if(!registered){
		registered = 1;
		atexit(rundtors);
	}
	d->next = dtors;
	dtors = d;
	unlock(&lk);
	return 0;
}
