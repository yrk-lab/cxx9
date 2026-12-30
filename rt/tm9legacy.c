/*
 * Seconds since the epoch to Tm, in UTC or the local zone: the 4th
 * edition's gmtime and localtime, whose time is a long (to 2038).
 * rt/tm9front.c is 9front's.
 */
#include <u.h>
#include <libc.h>

Tm*
__cxx_tm(Tm *p, vlong t, int local)
{
	*p = *(local ? localtime(t) : gmtime(t));
	return p;
}

/* localtime reads /env/timezone itself */
void
tzset(void)
{
}
