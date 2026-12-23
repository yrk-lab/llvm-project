/*
 * Threads in a program of libthread's (libthread.h).  A std::thread is a
 * process of libthread's, started with proccreate.
 *
 * A process switches between its threads, each with a stack and so with
 * exceptions of its own: unwind.c's state is kept for each thread, and so
 * is which std::thread it is.
 *
 * Every process has a list of its threads that have something to keep, in
 * a slot that is private to it.
 */
#include <u.h>
#include <libc.h>
#include <thread.h>
#include "threadimpl.h"
#include "libthread.h"

enum
{
	Procstack	= 4*1024*1024,
};

typedef struct Rec Rec;
typedef struct Recs Recs;

struct Rec
{
	void	*eh[3];		/* unwind.c's Eh */
	void	*self;		/* thread.c's Thread */
	int	id;
	Rec	*next;
};

struct Recs
{
	int	pid;
	Rec	*head;
};

typedef struct Launch Launch;
struct Launch
{
	void	(*fn)(void*);
	void	*arg;
	void	*self;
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

/* this process's list; a new process has a copy of its parent's slot */
static Recs*
recs(int make)
{
	Recs *l;

	if(slot == nil){
		if(!make)
			return nil;
		lock(&slotlk);
		if(slot == nil)
			slot = privalloc();
		unlock(&slotlk);
		if(slot == nil)
			sysfatal("C++: no private slot");
	}
	l = *slot;
	if(l != nil && l->pid == getpid())
		return l;
	if(!make)
		return nil;
	l = new(sizeof *l);
	l->pid = getpid();
	*slot = l;
	return l;
}

/* this thread's record; the others' that keep nothing any more go */
static Rec*
rec(int make)
{
	Proc *p;
	Recs *l;
	Rec *r, **rp;
	int id;

	if(_threadprocp == nil)
		return nil;	/* libthread's main hasn't run yet */
	l = recs(make);
	if(l == nil)
		return nil;
	p = *_threadprocp;
	id = 0;			/* exiting from the scheduler */
	if(p != nil && p->thread != nil)
		id = p->thread->id;
	for(rp = &l->head; (r = *rp) != nil;){
		if(r->id == id)
			return r;
		if(r->eh[0] == nil && r->eh[1] == nil && r->eh[2] == nil && r->self == nil){
			*rp = r->next;
			free(r);
		}else
			rp = &r->next;
	}
	if(!make)
		return nil;
	r = new(sizeof *r);
	r->id = id;
	r->next = l->head;
	l->head = r;
	return r;
}

static void*
eh(void)
{
	Rec *r;

	r = rec(1);
	return r != nil ? r->eh : nil;
}

static void*
self(void)
{
	Rec *r;

	r = rec(0);
	return r != nil ? r->self : nil;
}

static void
launched(void *a)
{
	Launch l;
	Recs *rs;
	Rec *r;

	l = *(Launch*)a;
	free(a);
	r = rec(1);
	r->self = l.self;
	l.fn(l.arg);
	r->self = nil;
	rs = recs(0);
	if(rs->head == r && r->next == nil){
		*slot = nil;
		free(r);
		free(rs);
	}
	threadexits(nil);
}

static int
start(void *self, void (*fn)(void*), void *arg)
{
	Launch *l;

	l = malloc(sizeof *l);
	if(l == nil)
		return -1;
	l->fn = fn;
	l->arg = arg;
	l->self = self;
	return proccreate(launched, l, Procstack);
}

/* threadexitsall ends them with a note, too late for abort */
static void
killkin(void)
{
	Proc *p;
	int me;

	me = getpid();
	lock(&_threadpq.lock);
	for(p = _threadpq.head; p != nil; p = p->next)
		if(p->pid != me && p->pid > 0)
			postnote(PNPROC, p->pid, "kill");
	unlock(&_threadpq.lock);
}

static void
exitall(char *s)
{
	threadexitsall(s);
}

Libthread	_cxxlibthread = {eh, self, start, killkin, exitall};
