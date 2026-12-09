/*
 * EDG's runtime is built with atexit (USE_ATEXIT): static
 * destructors are registered with libc's atexit, and its exit
 * calls the C exit, which Plan 9's libc does not have.  exits runs
 * the atexit functions and ends the process.  stdio's buffers
 * (rt/stdio.c) are flushed first: an atexit function registered
 * before stdio's own would run after its flush.
 */
#include <u.h>
#include <libc.h>

typedef struct FILE FILE;
extern int fflush(FILE*);

void
exit(int status)
{
	char buf[16];

	fflush(nil);
	if(status == 0)
		exits(nil);
	snprint(buf, sizeof buf, "%d", status);
	exits(buf);
}
