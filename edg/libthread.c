/*
 * Threads in a program that is also libthread's, as one using SDL
 * is (rt/cxx.h): libthread's main runs threadmain (threadmain.c), on
 * a stack in shared memory, and each std::thread is a process of
 * libthread's (proccreate), on one too.  The state is the process's, in
 * the same slot as proc.c's, so libthread's threads in one process share
 * it.
 */
#include <u.h>
#include <libc.h>
#include <thread.h>
#include "threadimpl.h"
#include "cxx.h"

typedef struct Launch Launch;

struct Launch
{
	void	(*fn)(void*);
	void	*arg;
	void	*state;
	void	**stk;
	ulong	size;
};

extern int	mainstacksize;

static char	*maintop;

static void
runmain(void *state, void (*f)(void*), void *arg)
{
	maintop = (char*)(&arg + 1);
	__cxx_tls = privalloc();
	*__cxx_tls = state;
	f(arg);
}

static void*
state(void)
{
	return __cxx_tls != nil ? *__cxx_tls : nil;
}

/* the stack is libthread's to make: its top is where it is nearly empty */
static void
launched(void *a)
{
	Launch l;

	l = *(Launch*)a;
	free(a);
	*__cxx_tls = l.state;
	*l.stk = (char*)(&a + 1) - l.size;
	l.fn(l.arg);
	threadexits(nil);
}

static int
start(void *state, void (*fn)(void*), void *arg, ulong size, void **stk)
{
	Launch *l;
	int id;

	l = malloc(sizeof *l);
	if(l == nil)
		return -1;
	l->fn = fn;
	l->arg = arg;
	l->state = state;
	l->stk = stk;
	l->size = size;
	id = proccreate(launched, l, size);
	if(id < 0)
		free(l);
	return id;
}

static void*
stack(ulong *size)
{
	*size = mainstacksize;
	return maintop - mainstacksize;
}

/* kill the other processes; how many */
static int
killkin(void)
{
	Proc *p;
	int me, n;

	me = getpid();
	n = 0;
	lock(&_threadpq.lock);
	for(p = _threadpq.head; p != nil; p = p->next)
		if(p->pid != me && p->pid > 0){
			postnote(PNPROC, p->pid, "kill");
			n++;
		}
	unlock(&_threadpq.lock);
	return n;
}

Libthread	_cxxlibthread = {runmain, state, start, stack, killkin};
