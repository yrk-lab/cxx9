/*
 * Seconds since the epoch to Tm, in UTC or the local zone: 9front's
 * tmtime and tzload, 64-bit.  rt/tm9legacy.c is the 4th edition's.
 * TZ, if set, names a zone in /adm/timezone; else /env/timezone.
 */
#include <u.h>
#include <libc.h>

static Tzone *tz;
static int loaded;

Tm*
__cxx_tm(Tm *p, vlong t, int local)
{
	char *z;

	if(local && !loaded){
		loaded = 1;
		tz = nil;
		if((z = getenv("TZ")) != nil && *z != 0)
			tz = tzload(z);
		free(z);
		if(tz == nil)
			tz = tzload("local");
	}
	return tmtime(p, t, local ? tz : nil);
}

void
tzset(void)
{
	loaded = 0;
}
