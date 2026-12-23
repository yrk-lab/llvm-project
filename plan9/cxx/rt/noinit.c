/* for a program without constructors or threads, and c++l's first link */
#include <u.h>
#include <libc.h>
#include "libthread.h"

void	(**_cxxinit[1])(void);
void	(*_cxxrunmain)(void (*)(void*), void*);
Libthread	*_cxxlt;
