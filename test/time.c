/* TZ naming a zone in /adm/timezone, and the ISO 8601 week */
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
	setenv("TZ", "US_Eastern", 1);
	tzset();
	localtime_r(&s, &t);
	check("US_Eastern", t.tm_hour == 5 && fmt("%Z %z", &t, "EDT -0400"));
	t.tm_isdst = -1;
	check("mktime", mktime(&t) == s);
	setenv("TZ", "GMT", 1);
	tzset();
	localtime_r(&s, &t);
	check("GMT", t.tm_hour == 9 && fmt("%z", &t, "+0000"));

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
