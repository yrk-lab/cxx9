/*
 * net.c's processes: the C library's own threads.  A program with
 * another C library that takes net.c has a __cxx_netproc and an __errno
 * of its own instead.
 */
#include <u.h>
#include <libc.h>

extern int	pthread_create(void**, void*, void *(*)(void*), void*);
extern int	pthread_detach(void*);

typedef struct Run Run;
struct Run
{
	void	(*f)(void*);
	void	*arg;
};

static void*
run(void *a)
{
	Run r;

	r = *(Run*)a;
	free(a);
	r.f(r.arg);
	return nil;
}

/* runs f(arg) in a process sharing memory; less than 0 if it can't */
int
__cxx_netproc(void (*f)(void*), void *arg)
{
	Run *r;
	void *t;

	if((r = malloc(sizeof *r)) == nil)
		return -1;
	r->f = f;
	r->arg = arg;
	if(pthread_create(&t, nil, run, r) != 0){
		free(r);
		return -1;
	}
	pthread_detach(t);
	return 0;
}
