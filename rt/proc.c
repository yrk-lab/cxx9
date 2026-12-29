/*
 * Threads as Plan 9 processes sharing memory (rfork RFPROC|RFMEM),
 * for rt/thread.c.
 *
 * Plan 9 gives each such process a stack of its own, a private copy
 * at the same addresses.  C++ hands objects on its stack to other
 * threads (a lambda's captures, a mutex a thread waits on), so, as
 * libthread does, the program runs on stacks in shared memory:
 * main's (__cxx_procmain) and each new process's (__cxx_procstart).
 * The private stacks are left for what must be each process's: a
 * slot there (privalloc) has the same address in every process and
 * each its own contents.  __cxx_tls is that slot; it holds the
 * thread's state.
 *
 * A process sharing memory is forked from the forker's private stack
 * (an rfork on a shared stack would leave two processes on it): the
 * point __cxx_procmain keeps for that, in a frame that every
 * process's private stack has, a copy of its forker's.
 *
 * When the program exits, the other processes are killed
 * (__cxx_killkin): first thing in exit and _Exit (exit.c,
 * stdlib.c), before the static destructors, which could wait for a
 * thread or crash under one still running; as an atexit function of
 * main's, for a program that calls exits; and when a note ends one of
 * them (signal.c).  A child that a process forked, to exec something,
 * has a copy of the list and is not in it: it kills nobody.
 *
 * onstack lays out launcher's frame as the Plan 9 compilers pass
 * arguments.  Above j[JMPBUFSP] is a word for the return pc, on amd64 two,
 * then the first argument's, then the second's.
 */
#include <u.h>
#include <libc.h>
#include "cxx.h"

enum
{
	Nprocs		= 256,		/* running at once */
};

typedef struct Start Start;
typedef struct Launch Launch;
typedef struct Fork Fork;

/* what to run on a new stack, at the top of it */
struct Start
{
	void	(*f)(void*);
	void	*arg;
};

/* a new process's work, run on its stack in shared memory */
struct Launch
{
	void	(*fn)(void*);
	void	*arg;
	void	*self;
	uchar	*stk;
	ulong	size;
	jmp_buf	back;		/* on its private stack, to end there */
};

/* a request to fork, made on a shared stack */
struct Fork
{
	void	(*fn)(void*);
	void	*arg;
	void	*self;
	uchar	*stk;
	ulong	size;
	jmp_buf	ret;		/* back to the requester */
	int	pid;
};

void	**__cxx_tls;		/* per process: its thread's state */
static Fork	**forkreq;	/* per process: its request */
static jmp_buf	forkpoint;	/* in __cxx_procmain's frame, on each private stack */
static int	pids[Nprocs];	/* the processes forked here */
static int	mainpid;
static Lock	pidlk;

/*
 * wait, a second at most, for a killed process to be gone; it
 * allocates nothing, as exit calls it holding malloc's lock
 */
void
__cxx_awaitgone(int pid)
{
	char buf[32];
	int i, fd;

	snprint(buf, sizeof buf, "/proc/%d/status", pid);
	for(i = 0; i < 100; i++){
		fd = open(buf, OREAD);
		if(fd < 0)
			return;
		close(fd);
		sleep(10);
	}
}

/* kill the program's other processes, once each, and wait for them */
void
__cxx_killkin(void)
{
	int i, me, ours, gone[Nprocs+1], n;

	if(_cxxlt != nil)
		_cxxlt->killkin();
	if(mainpid == 0)
		return;
	/* without the lock: a forked child's copy may be held for ever */
	me = getpid();
	ours = me == mainpid;
	for(i = 0; i < Nprocs && !ours; i++)
		ours = pids[i] == me;
	if(!ours)
		return;
	n = 0;
	lock(&pidlk);
	for(i = 0; i < Nprocs; i++)
		if(pids[i] != 0 && pids[i] != me){
			postnote(PNPROC, pids[i], "kill");
			gone[n++] = pids[i];
			pids[i] = 0;
		}
	if(mainpid != me){
		postnote(PNPROC, mainpid, "kill");
		gone[n++] = mainpid;
	}
	unlock(&pidlk);
	for(i = 0; i < n; i++)
		__cxx_awaitgone(gone[i]);
}

/* more than Nprocs at once: the rest are not killed at exit */
static void
addpid(int pid)
{
	int i;

	lock(&pidlk);
	for(i = 0; i < Nprocs; i++)
		if(pids[i] == 0){
			pids[i] = pid;
			break;
		}
	unlock(&pidlk);
}

static void
droppid(int pid)
{
	int i;

	lock(&pidlk);
	for(i = 0; i < Nprocs; i++)
		if(pids[i] == pid)
			pids[i] = 0;
	unlock(&pidlk);
}

/* run f(arg) on the stack stk[size], as libthread starts its threads; f does not return */
static void
launcher(int, Start *s)
{
	(*s->f)(s->arg);
	abort();
}

static void
onstack(uchar *stk, ulong size, void (*f)(void*), void *arg)
{
	jmp_buf j;
	uintptr *tos;
	Start *s;

	/* the second argument twice, for one word of return pc and for two */
	s = (Start*)((uintptr)&stk[size] & ~(uintptr)15) - 1;
	s->f = f;
	s->arg = arg;
	tos = (uintptr*)s;
	*--tos = (uintptr)s;
	*--tos = (uintptr)s;
	*--tos = 0;
	*--tos = 0;
	j[JMPBUFPC] = (uintptr)launcher + JMPBUFDPC;
	j[JMPBUFSP] = (uintptr)tos;
	longjmp(j, 1);
}

/* a new process, on its stack: the work, then back to its private stack */
static void
launched(void *a)
{
	Launch *l;

	l = a;
	*__cxx_tls = l->self;
	l->fn(l->arg);
	longjmp(l->back, 1);
}

/*
 * The program's main, f(arg), with self as its thread's state, on a
 * stack in shared memory.  This frame, on the private stack, is where
 * processes are forked (__cxx_procstart jumps here).
 */
void
__cxx_procmain(void *self, void (*f)(void*), void *arg, ulong size, void **stkp)
{
	Launch l, n;
	Fork *r;
	uchar *stk;
	int pid;
	ulong fcr;

	mainpid = getpid();
	fcr = getfcr();		/* a fork need not inherit it: 9legacy's 386 does not */
	__cxx_tls = privalloc();
	forkreq = (Fork**)privalloc();
	*__cxx_tls = self;
	*forkreq = nil;
	__cxx_noteinit();
	if(setjmp(forkpoint)){
		r = *forkreq;
		/* not into l, which is the forker's own */
		n.fn = r->fn;
		n.arg = r->arg;
		n.self = r->self;
		n.stk = r->stk;
		n.size = r->size;
		pid = rfork(RFPROC|RFMEM|RFNOWAIT);
		if(pid == 0){
			setfcr(fcr);
			*forkreq = nil;
			l = n;
			if(setjmp(l.back) == 0)
				onstack(l.stk, l.size, launched, &l);
			free(l.stk);
			droppid(getpid());
			_exits(nil);
		}
		if(pid > 0)
			addpid(pid);	/* here, before it can run long */
		r->pid = pid;
		longjmp(r->ret, 1);
	}
	atexit(__cxx_killkin);
	stk = malloc(size);
	if(stk == nil)
		sysfatal("no stack for main");
	*stkp = stk;
	onstack(stk, size, f, arg);
}

/*
 * A process sharing memory, running fn(arg) with self as its thread's
 * state, on a stack of size bytes, which goes to *stkp; its pid.
 */
int
__cxx_procstart(void *self, void (*fn)(void*), void *arg, ulong size, void **stkp)
{
	Fork r;

	r.fn = fn;
	r.arg = arg;
	r.self = self;
	r.pid = -1;
	r.size = size;
	r.stk = malloc(size);
	if(r.stk == nil)
		return -1;
	*stkp = r.stk;
	*forkreq = &r;
	if(setjmp(r.ret) == 0)
		longjmp(forkpoint, 1);
	*forkreq = nil;
	if(r.pid < 0)
		free(r.stk);
	return r.pid;
}
