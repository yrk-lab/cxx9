/*
 * rt/proc.c for a program that is also a libthread program, as one
 * using SDL over npe is: libthread's main runs threadmain
 * (threadmain.c), on a stack in shared memory, and each thread is
 * a process of libthread's (proccreate), on one too.  __edg9_tls
 * is the same per-process slot as proc.c's.  The other processes
 * end with the program in threadexitsall (exitthread.c).
 */
#include <u.h>
#include <libc.h>
#include <thread.h>

enum
{
	Procstack	= 4*1024*1024,
};

typedef struct Launch Launch;

struct Launch
{
	void	(*fn)(void*);
	void	*arg;
	void	*self;
};

void	**__edg9_tls;

/* threadexitsall kills them */
void
__edg9_killkin(void)
{
}

static void
launched(void *a)
{
	Launch l;

	l = *(Launch*)a;
	free(a);
	*__edg9_tls = l.self;
	l.fn(l.arg);
	threadexits(nil);
}

/* the program's main, f(arg), with self as its thread's state */
void
__edg9_procmain(void *self, void (*f)(void*), void *arg)
{
	__edg9_tls = privalloc();
	*__edg9_tls = self;
	f(arg);
}

/* a process sharing memory, running fn(arg) with self as its thread's state */
int
__edg9_procstart(void *self, void (*fn)(void*), void *arg)
{
	Launch *l;
	int id;

	l = malloc(sizeof *l);
	if(l == nil)
		return -1;
	l->fn = fn;
	l->arg = arg;
	l->self = self;
	id = proccreate(launched, l, Procstack);
	if(id < 0)
		free(l);
	return id;
}
