/*
 * POSIX sys/resource.h (rt/resource.c): the time used, of the calling
 * thread, and limits, which are all infinite.
 */
#ifndef __CXX_SYS_RESOURCE_H
#define __CXX_SYS_RESOURCE_H
#include <sys/types.h>
#include <sys/time.h>

#define RUSAGE_SELF	0
#define RUSAGE_CHILDREN	(-1)

#define RLIM_INFINITY	(~0ULL)
#define RLIMIT_CPU	0
#define RLIMIT_FSIZE	1
#define RLIMIT_DATA	2
#define RLIMIT_STACK	3
#define RLIMIT_CORE	4
#define RLIMIT_NOFILE	7
#define RLIMIT_AS	9
#define RLIM_NLIMITS	16

#ifdef __cplusplus
extern "C" {
#endif
struct rusage {
	struct timeval	ru_utime;
	struct timeval	ru_stime;
	long	ru_maxrss;	/* 0, as the rest */
	long	ru_ixrss;
	long	ru_idrss;
	long	ru_isrss;
	long	ru_minflt;
	long	ru_majflt;
	long	ru_nswap;
	long	ru_inblock;
	long	ru_oublock;
	long	ru_msgsnd;
	long	ru_msgrcv;
	long	ru_nsignals;
	long	ru_nvcsw;
	long	ru_nivcsw;
};
typedef unsigned long long	rlim_t;
struct rlimit {
	rlim_t	rlim_cur;
	rlim_t	rlim_max;
};
int	getrusage(int, struct rusage*);
int	getrlimit(int, struct rlimit*);
int	setrlimit(int, const struct rlimit*);
#ifdef __cplusplus
}
#endif

#endif
