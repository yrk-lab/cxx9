/* ISO C time.h over the native libc (rt/) */
#ifndef __EDG9_TIME_H
#define __EDG9_TIME_H
#include <stddef.h>

#define CLOCKS_PER_SEC	1000
#define TIME_UTC	1

extern "C" {
typedef long	clock_t;
typedef long long	time_t;
struct timespec {
	time_t	tv_sec;
	long	tv_nsec;
};
struct tm {
	int	tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year;
	int	tm_wday, tm_yday, tm_isdst;
};
clock_t	clock(void);
double	difftime(time_t, time_t);
time_t	mktime(struct tm*);
time_t	time(time_t*);
int	timespec_get(struct timespec*, int);
char*	asctime(const struct tm*);
char*	ctime(const time_t*);
struct tm*	gmtime(const time_t*);
struct tm*	localtime(const time_t*);
size_t	strftime(char*, size_t, const char*, const struct tm*);
}

#endif
