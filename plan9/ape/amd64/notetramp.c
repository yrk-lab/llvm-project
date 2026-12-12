/*
 * Notes for clang-built APE programs on amd64; replaces APE's
 * amd64/notetramp.c.
 *
 * The kernel calls a note handler, and resumes after noted(NSAVE),
 * the Plan 9 way: Ureg* at 8(SP), the message at 16(SP), SP not
 * 16-byte aligned.  The entries in notify.s turn that into a System
 * V call of _notifyfn or notecont.
 */
#include "../plan9/lib.h"
#include "../plan9/sys9.h"
#include <signal.h>
#include <setjmp.h>

/* A stack to hold pcs when signals nest */
#define MAXSIGSTACK 20
typedef struct Pcstack Pcstack;
static struct Pcstack {
	int sig;
	void (*hdlr)(int, char*, Ureg*);
	unsigned long long restorepc;
	Ureg *u;
} pcstack[MAXSIGSTACK];
static int nstack = 0;

extern int __NOTIFY(void*);
extern void _notifyentry(void);	/* notify.s */
extern void _notecontentry(void);	/* notify.s */
int (*_notifyfn)(void*, char*);

int
_NOTIFY(int (*f)(void*, char*))
{
	_notifyfn = f;
	return __NOTIFY(f != 0 ? (void*)_notifyentry : 0);
}

void
_notetramp(int sig, void (*hdlr)(int, char*, Ureg*), Ureg *u)
{
	Pcstack *p;

	if(nstack >= MAXSIGSTACK)
		_NOTED(1);	/* nesting too deep; just do system default */
	p = &pcstack[nstack];
	p->restorepc = u->pc;
	p->sig = sig;
	p->hdlr = hdlr;
	p->u = u;
	nstack++;
	u->pc = (unsigned long long)_notecontentry;
	_NOTED(2);	/* NSAVE: clear note but hold state */
}

void
_notecont(Ureg *u, char *s)
{
	Pcstack *p;
	void(*f)(int, char*, Ureg*);

	p = &pcstack[nstack-1];
	f = p->hdlr;
	u->pc = p->restorepc;
	nstack--;
	(*f)(p->sig, s, u);
	_NOTED(3);	/* NRSTR */
}

/* sigjmp_buf: savemask, blocked set, then jmp_buf (asm.s) */
enum {
	JBSAVE, JBBLOCKED, JBSP, JBPC, JBBX, JBBP, JBR12, JBR13, JBR14, JBR15
};

extern sigset_t	_psigblocked;

void
siglongjmp(sigjmp_buf j, int ret)
{
	struct Ureg *u;
	long long *jb;

	jb = (long long*)j;
	if(jb[JBSAVE])
		_psigblocked = jb[JBBLOCKED];
	if(nstack == 0 || pcstack[nstack-1].u->sp > (unsigned long long)jb[JBSP])
		longjmp((void*)&jb[JBSP], ret);
	u = pcstack[nstack-1].u;
	nstack--;
	u->ax = ret;
	if(ret == 0)
		u->ax = 1;
	u->pc = jb[JBPC];
	u->sp = jb[JBSP];
	u->bx = jb[JBBX];
	u->bp = jb[JBBP];
	u->r12 = jb[JBR12];
	u->r13 = jb[JBR13];
	u->r14 = jb[JBR14];
	u->r15 = jb[JBR15];
	_NOTED(3);	/* NRSTR */
}
