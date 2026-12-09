/*
 * EDG's runtime is built with atexit (USE_ATEXIT): static
 * destructors are registered with libc's atexit, and its exit
 * calls the C exit, which Plan 9's libc does not have.  exits runs
 * the atexit functions and ends the process.
 */
#include <u.h>
#include <libc.h>

void
exit(int status)
{
	char buf[16];

	if(status == 0)
		exits(nil);
	snprint(buf, sizeof buf, "%d", status);
	exits(buf);
}
