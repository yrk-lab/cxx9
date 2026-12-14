/*
 * rt/exit.c for a libthread program (procthread.c): stdio's
 * buffers are flushed, and threadexitsall ends the other processes,
 * then runs the atexit functions as exits does.
 */
#include <u.h>
#include <libc.h>
#include <thread.h>

typedef struct FILE FILE;
extern int fflush(FILE*);

void
exit(int status)
{
	char buf[16];

	fflush(nil);
	if(status == 0)
		threadexitsall(nil);
	snprint(buf, sizeof buf, "%d", status);
	threadexitsall(buf);
}
