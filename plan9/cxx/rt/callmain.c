/*
 * How a C++ program starts.  libc's _main calls _callmain; this one,
 * linked before libc's, runs the static constructors first, and what a
 * main returns is the exit status.  main itself is still main, so a
 * program whose main is libthread's works too.
 *
 * c++l puts in _cxxinit, the constructor tables of the program's
 * objects, by priority; if the program starts threads it also sets
 * _cxxrunmain, to run main on a stack that they can see.
 */
#include <u.h>
#include <libc.h>

typedef void (*Fn)(void);

void	**_privates;
int	_nprivates;

extern Fn	*_cxxinit[];
extern void	(*_cxxrunmain)(void (*)(void*), void*);
extern void	exit(int);

typedef struct Main Main;
struct Main
{
	int	(*main)(int, char**);
	int	argc;
	char	**argv;
};

static void
run(void *v)
{
	Main *m;
	Fn **t, *f;

	m = v;
	for(t = _cxxinit; *t != nil; t++)
		for(f = *t; *f != nil; f++)
			(*f)();
	exit(m->main(m->argc, m->argv));
}

/* argv follows argc on the stack */
void
_callmain(int (*mainfn)(int, char**), int argc, ...)
{
	void *privates[16];
	va_list argv;
	Main m;

	memset(privates, 0, sizeof privates);
	_privates = privates;
	_nprivates = nelem(privates);
	/*
	 * An invalid operation, a division by zero or an overflow gives a
	 * NaN or an infinity and goes on, which C and C++ programs expect;
	 * Plan 9 starts a program with them trapping.
	 */
	setfcr(getfcr() & ~(FPINVAL|FPZDIV|FPOVFL|FPUNFL|FPINEX));
	va_start(argv, argc);
	m.main = mainfn;
	m.argc = argc;
	m.argv = (char**)argv;
	if(_cxxrunmain != nil)
		_cxxrunmain(run, &m);
	run(&m);
}
