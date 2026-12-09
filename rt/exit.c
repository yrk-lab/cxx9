/*
 * EDG's runtime defines exit (static_init.c): it runs the static
 * destructors and calls _exit, which ends the process the Plan 9 way.
 */
#include <u.h>
#include <libc.h>

void
_exit(int status)
{
	char buf[16];

	if(status == 0)
		_exits(nil);
	snprint(buf, sizeof buf, "%d", status);
	_exits(buf);
}
