/* for a program without constructors or threads, and c++l's first link */
#include <u.h>
#include <libc.h>

void	(**_cxxinit[1])(void);
void	(*_cxxrunmain)(void (*)(void*), void*);
void	*(*_cxxeh)(void);
