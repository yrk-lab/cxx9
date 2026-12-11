/* ISO C time.h over the native libc (rt/) */
#ifndef __EDG9_TIME_H
#define __EDG9_TIME_H
#include <stddef.h>

#define CLOCKS_PER_SEC	1000
#define TIME_UTC	1
/* POSIX clocks (rt/time.c): both are nsec's */
#define CLOCK_REALTIME	0
#define CLOCK_MONOTONIC	1

/*
 * The native libc has time, gmtime, localtime, asctime and ctime
 * with other types (long, Tm); the ISO ones are rt/time.c's.
 */
#define time	__edg9_time
#define gmtime	__edg9_gmtime
#define localtime	__edg9_localtime
#define asctime	__edg9_asctime
#define ctime	__edg9_ctime

#ifdef __cplusplus
extern "C" {
#endif
typedef long	clock_t;
typedef long long	time_t;
typedef int	clockid_t;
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
int	clock_gettime(clockid_t, struct timespec*);
int	nanosleep(const struct timespec*, struct timespec*);
char*	asctime(const struct tm*);
char*	ctime(const time_t*);
struct tm*	gmtime(const time_t*);
struct tm*	localtime(const time_t*);
size_t	strftime(char*, size_t, const char*, const struct tm*);
#ifdef __cplusplus
}
#endif

#endif
