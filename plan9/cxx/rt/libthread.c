/*
 * What unwind.c keeps for each thread, in a program of libthread's; c++l
 * points _cxxeh here.  A process switches between its threads, each with a
 * stack and so with Contexts of its own.
 *
 * Every process has a list of its threads that have something to keep, in
 * a slot that is private to it.
 */
#include <u.h>
#include <libc.h>
#include <thread.h>
#include "threadimpl.h"

typedef struct Rec Rec;
typedef struct Recs Recs;

struct Rec
{
	void	*eh[3];		/* unwind.c's Eh */
	int	id;
	Rec	*next;
};

struct Recs
{
	int	pid;
	Rec	*head;
};

static Lock	slotlk;
static void	**slot;

static void*
new(ulong n)
{
	void *v;

	v = mallocz(n, 1);
	if(v == nil)
		sysfatal("C++: no memory for a thread");
	return v;
}

void*
_cxxlibthreadeh(void)
{
	Proc *p;
	Recs *l;
	Rec *r, **rp;
	int id;

	if(_threadprocp == nil)
		return nil;	/* libthread's main hasn't run yet */
	if(slot == nil){
		lock(&slotlk);
		if(slot == nil)
			slot = privalloc();
		unlock(&slotlk);
		if(slot == nil)
			sysfatal("C++: no private slot");
	}
	/* a new process has a copy of its parent's slot */
	l = *slot;
	if(l == nil || l->pid != getpid()){
		l = new(sizeof *l);
		l->pid = getpid();
		*slot = l;
	}
	p = *_threadprocp;
	id = 0;			/* exiting from the scheduler */
	if(p != nil && p->thread != nil)
		id = p->thread->id;
	for(rp = &l->head; (r = *rp) != nil;){
		if(r->id == id)
			return r->eh;
		if(r->eh[0] == nil && r->eh[1] == nil && r->eh[2] == nil){
			*rp = r->next;
			free(r);
		}else
			rp = &r->next;
	}
	r = new(sizeof *r);
	r->id = id;
	r->next = l->head;
	l->head = r;
	return r->eh;
}
