/*
 * abort, for std::terminate among others: libc's stops only the process
 * that calls it, and the program's other threads would wait for it.
 */
#include <u.h>
#include <libc.h>

extern void	__cxx_killkin(void);

_Noreturn void
abort(void)
{
	__cxx_killkin();
	while(*(volatile int*)0)
		;
}
