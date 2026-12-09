/*
 * errno for include/errno.h.  Plan 9 reports errors as strings
 * (errstr); rt/ sets errno only where ISO C says a function must.
 * One errno for the process: the C++ library here has no threads.
 */
#include <u.h>
#include <libc.h>

static int	errnum;

int*
__errno(void)
{
	return &errnum;
}
