/*
 * Over-aligned new (EDG's new_aligned.c, through lib_src/config.h)
 * allocates with posix_memalign; libc's mallocalign does it and
 * free releases it.
 */
#include <u.h>
#include <libc.h>

int
posix_memalign(void **p, usize align, usize size)
{
	*p = mallocalign(size, align, 0, 0);
	if(*p == nil)
		return -1;
	return 0;
}
