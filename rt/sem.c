/*
 * include/semaphore.h, on the kernel's semaphores: sem_t is one of
 * those.
 */
#include <u.h>
#include <libc.h>
#include "cxx.h"

enum
{
	/* include/errno.h */
	Eagain		= 11,
	Einval		= 22,
	Etimedout	= 110,
};

/* include/time.h */
typedef struct Timespec Timespec;
struct Timespec
{
	vlong	tv_sec;
	long	tv_nsec;
};

extern int*	__errno(void);

static int
fail(int e)
{
	*__errno() = e;
	return -1;
}

int
sem_init(long *s, int, uint n)
{
	if(n > 0x7fffffff)
		return fail(Einval);
	*s = n;
	return 0;
}

int
sem_destroy(long*)
{
	return 0;
}

int
sem_wait(long *s)
{
	__cxx_semdown(s, -1);
	return 0;
}

int
sem_trywait(long *s)
{
	int r;

	while((r = semacquire(s, 0)) < 0)
		;	/* a note: again */
	return r > 0 ? 0 : fail(Eagain);
}

int
sem_timedwait(long *s, Timespec *abs)
{
	vlong ms;

	ms = (abs->tv_sec*1000000000LL + abs->tv_nsec - nsec() + 999999) / 1000000;
	if(ms < 0)
		ms = 0;
	return __cxx_semdown(s, ms) ? 0 : fail(Etimedout);
}

int
sem_post(long *s)
{
	semrelease(s, 1);
	return 0;
}

int
sem_getvalue(long *s, int *n)
{
	*n = *s;
	return 0;
}
