/*
 * Exceptions, as LLVM's -fsjlj-exceptions has them: a function with
 * something to catch or destroy puts a Context on its stack, linked to
 * its callers', and notes in it which call it is making.  To throw is to
 * go through these, asking each one's personality function (libc++abi's
 * __gxx_personality_sj0) what the function wants, and to jump there.
 * Functions without one, 6c's among them, are passed over: 6c's callees
 * save no registers, so there is nothing to restore for them.
 *
 * This is libunwind's Unwind-sjlj.c for Plan 9's threads, with room for a
 * whole pointer in arg.
 */
#include <u.h>
#include <libc.h>

enum
{
	/* libunwind's unwind.h */
	Fatalphase2	= 2,
	Fatalphase1	= 3,
	Endofstack	= 5,
	Handlerfound	= 6,
	Installcontext	= 7,
	Continueunwind	= 8,

	Searchphase	= 1,
	Cleanupphase	= 2,
	Handlerframe	= 4,
};

typedef struct Context Context;
typedef struct Exception Exception;
typedef struct Eh Eh;

struct Exception
{
	uvlong	class;
	void	(*cleanup)(int, Exception*);
	uintptr	private1;
	uintptr	handler;	/* the Context that catches it */
};

/* llvm/lib/CodeGen/SjLjEHPrepare.cpp */
struct Context
{
	Context	*prev;
	uvlong	call;		/* number of the call; then of where to go on */
	uvlong	arg[4];
	int	(*personality)(int, int, uvlong, Exception*, Context*);
	uintptr	lsda;
	void	*jbuf[5];	/* frame pointer, pc, stack pointer */
};

/* each thread's */
struct Eh
{
	Context	*top;
	/* libc++abi's __cxa_eh_globals */
	void	*caught;
	uint	nuncaught;
};

extern void	*(*_cxxeh)(void);
extern void	*__cxx_eh(void);

static Eh*
eh(void)
{
	Eh *e;

	if(_cxxeh != nil && (e = _cxxeh()) != nil)
		return e;
	return __cxx_eh();
}

void*
__cxa_get_globals(void)
{
	return &eh()->caught;
}

void*
__cxa_get_globals_fast(void)
{
	return &eh()->caught;
}

void
_Unwind_SjLj_Register(Context *c)
{
	Eh *e;

	e = eh();
	c->prev = e->top;
	e->top = c;
}

void
_Unwind_SjLj_Unregister(Context *c)
{
	eh()->top = c->prev;
}

/* go to who caught it, by way of all that have something to destroy */
static int
phase2(Exception *x)
{
	Eh *e;
	Context *c;
	int act;

	e = eh();
	for(c = e->top; c != nil; c = c->prev){
		if(c->personality == nil)
			continue;
		act = Cleanupphase;
		if((uintptr)c == x->handler)
			act |= Handlerframe;
		switch(c->personality(1, act, x->class, x, c)){
		case Continueunwind:
			if(act & Handlerframe)
				return Fatalphase2;
			break;
		case Installcontext:
			e->top = c;
			__builtin_longjmp(c->jbuf, 1);
		default:
			return Fatalphase2;
		}
	}
	return Endofstack;
}

/* returns only if nothing catches it */
int
_Unwind_SjLj_RaiseException(Exception *x)
{
	Context *c;

	x->private1 = 0;
	x->handler = 0;
	for(c = eh()->top; c != nil; c = c->prev){
		if(c->personality == nil)
			continue;
		switch(c->personality(1, Searchphase, x->class, x, c)){
		case Handlerfound:
			x->handler = (uintptr)c;
			return phase2(x);
		case Continueunwind:
			break;
		default:
			return Fatalphase1;
		}
	}
	return Endofstack;
}

/* go on after a function has destroyed its objects */
void
_Unwind_SjLj_Resume(Exception *x)
{
	phase2(x);
	fprint(2, "C++: can't go on unwinding\n");
	abort();
}

int
_Unwind_SjLj_Resume_or_Rethrow(Exception *x)
{
	return _Unwind_SjLj_RaiseException(x);
}

void
_Unwind_DeleteException(Exception *x)
{
	if(x->cleanup != nil)
		x->cleanup(1, x);	/* _URC_FOREIGN_EXCEPTION_CAUGHT */
}

uintptr
_Unwind_GetLanguageSpecificData(Context *c)
{
	return c->lsda;
}

uintptr
_Unwind_GetGR(Context *c, int i)
{
	return c->arg[i];
}

void
_Unwind_SetGR(Context *c, int i, uintptr v)
{
	c->arg[i] = v;
}

/* one more than the call's number, as a return address is after its call */
uintptr
_Unwind_GetIP(Context *c)
{
	return c->call + 1;
}

void
_Unwind_SetIP(Context *c, uintptr v)
{
	c->call = v - 1;
}

uintptr
_Unwind_GetRegionStart(Context*)
{
	return 0;
}
