/*
 * include/sys/resource.h: the time used, from times(2); Plan 9 counts
 * none of the rest and has no limits to ask for or set.
 */
#include <u.h>
#include <libc.h>

enum
{
	/* include/errno.h */
	Einval	= 22,

	/* include/sys/resource.h */
	Self	= 0,
	Children	= -1,
};

/* include/sys/time.h and include/sys/resource.h */
typedef struct Timeval Timeval;
typedef struct Rusage Rusage;
struct Timeval
{
	vlong	tv_sec;
	long	tv_usec;
};
struct Rusage
{
	Timeval	utime;
	Timeval	stime;
	long	rest[14];
};

extern int*	__errno(void);

static Timeval
tv(long ms)
{
	Timeval t;

	t.tv_sec = ms/1000;
	t.tv_usec = ms%1000 * 1000;
	return t;
}

/* a thread is a process here: Self is the calling thread */
int
getrusage(int who, Rusage *r)
{
	long t[4];

	if(who != Self && who != Children){
		*__errno() = Einval;
		return -1;
	}
	memset(r, 0, sizeof *r);
	times(t);
	if(who == Children){
		t[0] = t[2];
		t[1] = t[3];
	}
	r->utime = tv(t[0]);
	r->stime = tv(t[1]);
	return 0;
}

int
getrlimit(int, uvlong *l)
{
	l[0] = ~0ULL;	/* RLIM_INFINITY */
	l[1] = ~0ULL;
	return 0;
}

int
setrlimit(int, uvlong *l)
{
	if(l[0] == ~0ULL)
		return 0;
	*__errno() = Einval;
	return -1;
}
