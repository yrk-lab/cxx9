/*
 * POSIX sys/times.h (rt/unix.c), in milliseconds (sysconf(_SC_CLK_TCK)
 * is 1000).  The native libc's times has other types; this is
 * __cxx_times.
 */
#ifndef __CXX_SYS_TIMES_H
#define __CXX_SYS_TIMES_H
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif
struct tms {
	clock_t	tms_utime;
	clock_t	tms_stime;
	clock_t	tms_cutime;
	clock_t	tms_cstime;
};
#define times	__cxx_times
clock_t	times(struct tms*);
#ifdef __cplusplus
}
#endif

#endif
