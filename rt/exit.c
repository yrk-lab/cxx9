/*
 * exits runs the atexit functions, the static objects' destructors
 * (atexit.c) among them, and ends the process.  stdio's buffers
 * (rt/stdio.c) are flushed first: an atexit function registered before
 * stdio's own would run after its flush.  The program's other processes
 * are killed first (proc.c), holding malloc's lock, so that none dies
 * holding it and leaves the destructors' frees waiting for ever.
 */
#include <u.h>
#include <libc.h>
#include <pool.h>
#include "cxx.h"

typedef struct FILE FILE;
extern int fflush(FILE*);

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
	mainmem->lock(mainmem);
	__cxx_killkin();
	mainmem->unlock(mainmem);
	if(_cxxlt != nil)
		_cxxlt->exitall(s);
	exits(s);
}
