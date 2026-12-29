/*
 * exits runs the atexit functions, the static objects' destructors
 * (atexit.c) among them, and ends the process.  stdio's buffers
 * (rt/stdio.c) are flushed first: an atexit function registered before
 * stdio's own would run after its flush.  The program's other processes
 * are killed first (proc.c); if there were any, the process ends at
 * once, as one of them may have died holding malloc's lock, which the
 * destructors would wait on for ever.
 */
#include <u.h>
#include <libc.h>
#include "cxx.h"

typedef struct FILE FILE;
extern int fflush(FILE*);

void
exit(int status)
{
	char buf[16], *s;

	__cxx_threaddtors();
	fflush(nil);
	s = nil;
	if(status != 0){
		snprint(buf, sizeof buf, "%d", status);
		s = buf;
	}
	if(__cxx_killkin() > 0)
		_exits(s);
	exits(s);
}
