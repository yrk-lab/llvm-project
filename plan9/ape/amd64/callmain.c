/*
 * Replaces APE's plan9/callmain.c for clang: _main (main9.s)
 * passes argv as a pointer instead of leaving it on the stack
 * behind the last argument, and C++ static constructors in
 * .init_array run before main.
 */
#include "../plan9/lib.h"
#include "../plan9/sys9.h"
#include <stdlib.h>
#include <string.h>
#include <fenv.h>

extern	void _envsetup(void);
extern	char **environ;
extern	int *_errnoloc;
extern	int main(int, char**, char**);

typedef void (*Initfn)(int, char**, char**);
extern Initfn __init_array_start[], __init_array_end[];

void **_privates;
int _nprivates;
char *_plan9err;

enum{
	NPRIVATES=16,
};

void
_callmain(int argc, char **argv)
{
	int err0;	/* errno: errno.h makes the name a macro */
	char err[ERRMAX];
	void *privates[NPRIVATES];
	Initfn *f;

	/*
	 * Mask the floating-point traps Plan 9 enables: C99 programs
	 * expect NaNs and infinities, not notes.
	 */
	fesetenv(FE_DFL_ENV);
	memset(privates, 0, sizeof(privates));
	err[0] = '\0';
	_privates = privates;
	_nprivates = NPRIVATES;
	err0 = 0;
	_errnoloc = &err0;
	_plan9err = &err[0];
	_envsetup();
	for(f = __init_array_start; f < __init_array_end; f++)
		(*f)(argc, argv, environ);
	exit(main(argc, argv, environ));
}
