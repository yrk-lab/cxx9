/* POSIX TZ rules, the ISO 8601 week and dates far from 1970 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int	failed;

static void
check(char *what, int ok)
{
	printf("%s: %s\n", what, ok ? "ok" : "FAIL");
	if(!ok)
		failed = 1;
}

static int
fmt(char *f, struct tm *t, char *want)
{
	char buf[64];

	strftime(buf, sizeof buf, f, t);
	if(strcmp(buf, want) == 0)
		return 1;
	printf("\t%s gave %s, not %s\n", f, buf, want);
	return 0;
}

int
main(void)
{
	struct tm t;
	time_t s;

	s = 1720000000;	/* 2024-07-03 09:46:40 UTC */
	setenv("TZ", "EST+05EDT,M3.2.0,M11.1.0", 1);
	tzset();
	localtime_r(&s, &t);
	check("summer", t.tm_hour == 5 && t.tm_isdst == 1 && t.tm_gmtoff == -14400
		&& fmt("%Z %z", &t, "EDT -0400"));
	t.tm_isdst = -1;
	check("mktime", mktime(&t) == s);
	s = 1700000000;	/* 2023-11-14 22:13:20 UTC */
	localtime_r(&s, &t);
	check("winter", t.tm_hour == 17 && t.tm_isdst == 0 && fmt("%Z", &t, "EST"));
	setenv("TZ", "STD-1DST,M4.1.0,M10.1.0", 1);
	tzset();
	s = 1720000000;
	localtime_r(&s, &t);
	check("east", t.tm_hour == 11 && t.tm_isdst == 1 && fmt("%z", &t, "+0200"));

	s = -2082844800;	/* 1904-01-01 */
	s += 59*86400;
	gmtime_r(&s, &t);
	check("1904", t.tm_year == 4 && t.tm_mon == 1 && t.tm_mday == 29
		&& t.tm_yday == 59 && t.tm_wday == 1);
	s = 1104537600;	/* 2005-01-01, a Saturday, in 2004's week 53 */
	gmtime_r(&s, &t);
	check("isoweek", fmt("%G %g %V", &t, "2004 04 53"));
	s = 1230768000 - 3*86400;	/* 2008-12-29, in 2009's week 1 */
	gmtime_r(&s, &t);
	check("isoweek next", fmt("%G %V %u", &t, "2009 01 1"));
	printf("time: %s\n", failed ? "FAIL" : "PASS");
	exit(failed);
	return 0;
}
