/*
 * exits runs the atexit functions, the static objects' destructors
 * (atexit.c) among them, and ends the process.  stdio's buffers
 * (rt/stdio.c) are flushed first: an atexit function registered before
 * stdio's own would run after its flush.  The program's other processes
 * are killed first (proc.c).
 */
#include <u.h>
#include <libc.h>

typedef struct FILE FILE;
extern int fflush(FILE*);
extern void __cxx_killkin(void);
extern void __cxx_threaddtors(void);

void
exit(int status)
{
	char buf[16];

	__cxx_threaddtors();
	fflush(nil);
	__cxx_killkin();
	if(status == 0)
		exits(nil);
	snprint(buf, sizeof buf, "%d", status);
	exits(buf);
}
