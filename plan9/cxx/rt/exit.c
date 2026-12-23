/*
 * exits runs the atexit functions, the static objects' destructors
 * (atexit.c) among them, and ends the process.  stdio's buffers
 * (rt/stdio.c) are flushed first: an atexit function registered before
 * stdio's own would run after its flush.  The program's other processes
 * are killed first (proc.c).
 */
#include <u.h>
#include <libc.h>
#include "libthread.h"

typedef struct FILE FILE;
extern int fflush(FILE*);
extern void __cxx_killkin(void);
extern void __cxx_threaddtors(void);

void
exit(int status)
{
	static char buf[16];	/* threadexitsall's other processes read it */
	char *s;

	__cxx_threaddtors();
	fflush(nil);
	s = nil;
	if(status != 0){
		snprint(buf, sizeof buf, "%d", status);
		s = buf;
	}
	if(_cxxlt != nil)
		_cxxlt->exitall(s);
	__cxx_killkin();
	exits(s);
}
