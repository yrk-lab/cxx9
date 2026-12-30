/* ISO C time.h over the native libc (rt/) */
#ifndef __CXX_TIME_H
#define __CXX_TIME_H
#include <stddef.h>

#define CLOCKS_PER_SEC	1000
#define TIME_UTC	1
/* POSIX clocks (rt/time.c): both are nsec's */
#define CLOCK_REALTIME	0
#define CLOCK_MONOTONIC	1
#define CLOCK_PROCESS_CPUTIME_ID	2
#define CLOCK_THREAD_CPUTIME_ID	3

/*
 * The native libc has time, gmtime, localtime, asctime and ctime
 * with other types (long, Tm); the ISO ones are rt/time.c's.  In C++
 * they overload the native ones, where <libc.h> is included too.
 */
#ifdef __cplusplus
#define __CXX_OVER	extern "C++"
#else
#define __CXX_OVER
#endif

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
	long	tm_gmtoff;	/* POSIX 2024: seconds east of UTC */
	const char	*tm_zone;	/* and the zone's name */
};
clock_t	clock(void);
double	difftime(time_t, time_t);
time_t	mktime(struct tm*);
__CXX_OVER time_t	time(time_t*) __asm__("__cxx_time");
int	timespec_get(struct timespec*, int);
int	clock_gettime(clockid_t, struct timespec*);
int	clock_getres(clockid_t, struct timespec*);
void	tzset(void);
int	nanosleep(const struct timespec*, struct timespec*);
__CXX_OVER char*	asctime(const struct tm*) __asm__("__cxx_asctime");
__CXX_OVER char*	ctime(const time_t*) __asm__("__cxx_ctime");
__CXX_OVER struct tm*	gmtime(const time_t*) __asm__("__cxx_gmtime");
__CXX_OVER struct tm*	localtime(const time_t*) __asm__("__cxx_localtime");
struct tm*	gmtime_r(const time_t*, struct tm*);
struct tm*	localtime_r(const time_t*, struct tm*);
time_t	timegm(struct tm*);
size_t	strftime(char*, size_t, const char*, const struct tm*);
#ifdef __cplusplus
}
#endif

#endif
