/*
 * POSIX threads for include/pthread.h, as far as libc++ uses them,
 * over rt/proc.c's processes, and what else is each thread's: errno and
 * the destructors of thread_local objects.  The function-local statics'
 * guards (__cxa_guard_*) are here too.
 *
 * A thread's state (cxx.h) is in front of its Thread, in one block of
 * memory; the main thread's is the front end's.
 *
 *	pthread_mutex_t	a Lock over the rest; who finds it taken counts
 *			itself a waiter and waits on the semaphore, and
 *			the holder hands it over by upping that.
 *	pthread_cond_t	a Lock and a queue of the threads waiting, each
 *			on a semaphore of its own: a signal wakes the
 *			first, so a waiter that comes later cannot take
 *			its wakeup.
 * The semaphores are the kernel's (semacquire).
 */
#include <u.h>
#include <libc.h>
#include <tos.h>
#include "cxx.h"

enum
{
	Nkeys		= 64,

	/* include/errno.h */
	Eagain		= 11,
	Ebusy		= 16,
	Einval		= 22,
	Edeadlk		= 35,
	Etimedout	= 110,

	Mainstack	= 16*1024*1024,
	Procstack	= 4*1024*1024,
	Minstack	= 16*1024,	/* include/pthread.h: PTHREAD_STACK_MIN */

	Recursive	= 1,	/* PTHREAD_MUTEX_RECURSIVE */
	Nprocessors	= 84,	/* _SC_NPROCESSORS_ONLN */
	Pagesize	= 30,	/* _SC_PAGE_SIZE */
	Physpages	= 85,	/* _SC_PHYS_PAGES */
	Clktck		= 2,	/* _SC_CLK_TCK */
	Iovmax		= 60,	/* _SC_IOV_MAX */
};

typedef struct Thread Thread;
typedef struct Dtor Dtor;
typedef struct Attr Attr;
typedef struct Mutex Mutex;
typedef struct Mutexattr Mutexattr;
typedef struct Cond Cond;
typedef struct Once Once;
typedef struct Timespec Timespec;

/* a thread_local object's destructor */
struct Dtor
{
	void	(*fn)(void*);
	void	*arg;
	Dtor	*next;
};

struct Thread
{
	void	*state;
	int	pid;
	void	*stk;		/* its lowest address */
	ulong	stksize;
	Dtor	*dtors;
	int	errnum;
	void	*key[Nkeys];
	void	*(*fn)(void*);
	void	*arg;
	void	*ret;
	long	done;		/* semaphore: upped when it has returned */
	Lock	lk;
	int	detached;
	int	exited;
	long	wsem;		/* waiting on a condition variable */
	Thread	*wnext;
	jmp_buf	exitjmp;	/* pthread_exit */
	struct __cxx_cleanup	*cleanup;
};

/* include/pthread.h */
struct __cxx_cleanup
{
	void	(*__fn)(void*);
	void	*__arg;
	struct __cxx_cleanup	*__next;
};

struct Attr
{
	void	*stk;
	usize	stksize;
	int	detached;
};

struct Mutex
{
	long	lk[4];
	long	sem;
	int	locked;
	int	waiters;
	int	depth;
	int	kind;
	Thread	*owner;
};

struct Mutexattr
{
	int	kind;
};

struct Cond
{
	long	lk[4];
	Thread	*head;
	Thread	*tail;
};

struct Once
{
	long	lk[4];
	int	done;
};

/* include/time.h */
struct Timespec
{
	vlong	tv_sec;
	long	tv_nsec;
};

typedef char lockfits[sizeof(Lock) <= sizeof(((Mutex*)0)->lk) ? 1 : -1];

static Thread	mainthread;
static Lock	keylk;
static void	(*keydtor[Nkeys])(void*);
static int	nkeys;
static Lock	guardlk;

/*
 * In a program of libthread's, its own threads and processes are all the
 * main thread here.
 */
static Thread*
self(void)
{
	uchar *s;

	if(_cxxlt != nil)
		s = _cxxlt->state();
	else
		s = __cxx_tls != nil ? *__cxx_tls : nil;
	if(s == nil)
		return &mainthread;
	return *(Thread**)(s + __cxx_statesize);
}

/* run the program's main, f(arg), as its first thread */
void
__cxx_runmain(void (*f)(void*), void *arg)
{
	uchar *s;

	s = (uchar*)__cxx_mainstate;
	*(Thread**)(s + __cxx_statesize) = &mainthread;
	mainthread.state = s;
	mainthread.pid = getpid();
	if(_cxxlt != nil)
		_cxxlt->runmain(s, f, arg);
	else{
		mainthread.stksize = Mainstack;
		__cxx_procmain(s, f, arg, Mainstack, &mainthread.stk);
	}
}

/* include/errno.h */
int*
__errno(void)
{
	return &self()->errnum;
}

/* in a program without threads the main thread needs no __cxx_runmain */
void*
__cxx_state(void)
{
	Thread *t;

	t = self();
	return t->state != nil ? t->state : __cxx_mainstate;
}

/* down a semaphore, waiting up to ms (<0: no end): 1, or 0 when the time ran out */
int
__cxx_semdown(long *s, vlong ms)
{
	int r;

	for(;;){
		if(ms < 0)
			r = semacquire(s, 1);
		else
			r = tsemacquire(s, ms);
		if(r >= 0)
			return r > 0;
		/* a note: again */
	}
}

/* C++ ABI: register a thread_local object's destructor */
int
__cxa_thread_atexit(void (*fn)(void*), void *arg, void*)
{
	Dtor *d;

	d = malloc(sizeof *d);
	if(d == nil)
		return -1;
	d->fn = fn;
	d->arg = arg;
	d->next = self()->dtors;
	self()->dtors = d;
	return 0;
}

/* destroy this thread's thread_local objects; exit does it too, for its thread */
void
__cxx_threaddtors(void)
{
	Dtor *d;

	while((d = self()->dtors) != nil){
		self()->dtors = d->next;
		d->fn(d->arg);
		free(d);
	}
}

/* a new thread: run, let go of the keys' values, say done */
static void
threadstart(void *a)
{
	Thread *t;
	int i, d;
	void *v;

	t = a;
	t->pid = getpid();
	if(setjmp(t->exitjmp) == 0)
		t->ret = t->fn(t->arg);
	__cxx_threaddtors();
	for(i = 0; i < nkeys; i++)
		if(keydtor[i] != nil && (v = t->key[i]) != nil){
			t->key[i] = nil;
			keydtor[i](v);
		}
	lock(&t->lk);
	t->exited = 1;
	d = t->detached;
	unlock(&t->lk);
	if(d)
		free(t->state);
	else
		semrelease(&t->done, 1);
}

int
pthread_create(Thread **id, Attr *a, void *(*fn)(void*), void *arg)
{
	Thread *t;
	uchar *s;
	int (*start)(void*, void (*)(void*), void*, ulong, void**);

	start = _cxxlt != nil ? _cxxlt->start : __cxx_procstart;
	if(_cxxlt == nil && __cxx_tls == nil)
		return Eagain;
	s = mallocz(__cxx_statesize + 8 + sizeof *t, 1);
	if(s == nil)
		return Eagain;
	t = (Thread*)(s + __cxx_statesize + 8);
	*(Thread**)(s + __cxx_statesize) = t;
	t->state = s;
	t->fn = fn;
	t->arg = arg;
	t->stksize = Procstack;
	if(a != nil){
		if(a->stksize != 0)
			t->stksize = a->stksize;
		t->detached = a->detached;
	}
	if(start(s, threadstart, t, t->stksize, &t->stk) < 0){
		free(s);
		return Eagain;
	}
	*id = t;
	return 0;
}

int
pthread_join(Thread *t, void **ret)
{
	if(t == self())
		return Edeadlk;
	__cxx_semdown(&t->done, -1);
	if(ret != nil)
		*ret = t->ret;
	free(t->state);
	return 0;
}

int
pthread_detach(Thread *t)
{
	int e;

	lock(&t->lk);
	e = t->exited;
	t->detached = 1;
	unlock(&t->lk);
	if(e)
		free(t->state);
	return 0;
}

void
__cxx_cleanpush(struct __cxx_cleanup *c)
{
	Thread *t;

	t = self();
	c->__next = t->cleanup;
	t->cleanup = c;
}

void
__cxx_cleanpop(int run)
{
	Thread *t;
	struct __cxx_cleanup *c;

	t = self();
	c = t->cleanup;
	t->cleanup = c->__next;
	if(run)
		c->__fn(c->__arg);
}

/* the main thread's exit ends the program */
void
pthread_exit(void *ret)
{
	Thread *t;

	t = self();
	while(t->cleanup != nil)
		__cxx_cleanpop(1);
	if(t == &mainthread)
		exit(0);
	t->ret = ret;
	longjmp(t->exitjmp, 1);
}

Thread*
pthread_self(void)
{
	return self();
}

int
pthread_equal(Thread *a, Thread *b)
{
	return a == b;
}

int
pthread_attr_init(Attr *a)
{
	memset(a, 0, sizeof *a);
	a->stksize = Procstack;
	return 0;
}

int
pthread_attr_destroy(Attr*)
{
	return 0;
}

int
pthread_attr_setdetachstate(Attr *a, int detached)
{
	a->detached = detached;
	return 0;
}

int
pthread_attr_getdetachstate(Attr *a, int *detached)
{
	*detached = a->detached;
	return 0;
}

int
pthread_attr_setstacksize(Attr *a, usize size)
{
	if(size < Minstack || size > 0x7fffffff)
		return Einval;
	a->stksize = size;
	return 0;
}

int
pthread_attr_getstacksize(Attr *a, usize *size)
{
	*size = a->stksize;
	return 0;
}

/* a thread's stack is its own: one given cannot be used */
int
pthread_attr_setstack(Attr*, void*, usize)
{
	return Einval;
}

int
pthread_attr_getstack(Attr *a, void **stk, usize *size)
{
	*stk = a->stk;
	*size = a->stksize;
	return 0;
}

/*
 * Where a running thread's stack is, and its size.  A new thread's is
 * known when it has started.  libthread's own threads can ask only for
 * themselves, and main, when it has not gone to a stack of its own, is on
 * the process's.
 */
int
pthread_getattr_np(Thread *t, Attr *a)
{
	ulong size;

	memset(a, 0, sizeof *a);
	a->detached = t->detached;
	if(t != &mainthread){
		while(*(void *volatile*)&t->stk == nil)
			sleep(0);
		a->stk = t->stk;
		a->stksize = t->stksize;
	}else if(_cxxlt != nil){
		if(self() != t)
			return Einval;
		a->stk = _cxxlt->stack(&size);
		a->stksize = size;
	}else if(t->stk != nil){
		a->stk = t->stk;
		a->stksize = t->stksize;
	}else{
		a->stksize = Mainstack;
		a->stk = (uchar*)(((uintptr)(_tos + 1) + 4095) & ~(uintptr)4095) - Mainstack;
	}
	return 0;
}

/* the process a thread is, for /proc; 0 if it has not started yet */
int
pthread_gettid_np(Thread *t)
{
	return t == &mainthread && t->pid == 0 ? getpid() : t->pid;
}

/* ps -a shows the name after the program's */
int
pthread_setname_np(Thread *t, char *name)
{
	char buf[32];
	int fd;

	snprint(buf, sizeof buf, "/proc/%d/args", pthread_gettid_np(t));
	if((fd = open(buf, OWRITE|OCEXEC)) < 0)
		return Einval;
	write(fd, name, strlen(name)+1);
	close(fd);
	return 0;
}

int
pthread_key_create(uint *key, void (*dtor)(void*))
{
	lock(&keylk);
	if(nkeys == Nkeys){
		unlock(&keylk);
		return Eagain;
	}
	keydtor[nkeys] = dtor;
	*key = nkeys++;
	unlock(&keylk);
	return 0;
}

int
pthread_key_delete(uint key)
{
	if(key >= nkeys)
		return Einval;
	keydtor[key] = nil;
	return 0;
}

void*
pthread_getspecific(uint key)
{
	if(key >= Nkeys)
		return nil;
	return self()->key[key];
}

int
pthread_setspecific(uint key, void *v)
{
	if(key >= Nkeys)
		return Einval;
	self()->key[key] = v;
	return 0;
}

int
pthread_once(Once *o, void (*fn)(void))
{
	lock((Lock*)o->lk);
	if(!o->done){
		fn();
		o->done = 1;
	}
	unlock((Lock*)o->lk);
	return 0;
}

int
pthread_mutexattr_init(Mutexattr *a)
{
	a->kind = 0;
	return 0;
}

int
pthread_mutexattr_destroy(Mutexattr*)
{
	return 0;
}

int
pthread_mutexattr_settype(Mutexattr *a, int kind)
{
	a->kind = kind;
	return 0;
}

int
pthread_mutex_init(Mutex *m, Mutexattr *a)
{
	memset(m, 0, sizeof *m);
	if(a != nil)
		m->kind = a->kind;
	return 0;
}

int
pthread_mutex_destroy(Mutex*)
{
	return 0;
}

int
pthread_mutex_lock(Mutex *m)
{
	Thread *me;

	me = self();
	if(m->kind == Recursive && m->owner == me){
		m->depth++;
		return 0;
	}
	lock((Lock*)m->lk);
	if(!m->locked){
		m->locked = 1;
		unlock((Lock*)m->lk);
	}else{
		m->waiters++;
		unlock((Lock*)m->lk);
		__cxx_semdown(&m->sem, -1);	/* handed over: locked stays 1 */
	}
	m->owner = me;
	m->depth = 1;
	return 0;
}

int
pthread_mutex_trylock(Mutex *m)
{
	Thread *me;

	me = self();
	if(m->kind == Recursive && m->owner == me){
		m->depth++;
		return 0;
	}
	lock((Lock*)m->lk);
	if(m->locked){
		unlock((Lock*)m->lk);
		return Ebusy;
	}
	m->locked = 1;
	unlock((Lock*)m->lk);
	m->owner = me;
	m->depth = 1;
	return 0;
}

int
pthread_mutex_unlock(Mutex *m)
{
	if(m->kind == Recursive && --m->depth > 0)
		return 0;
	m->owner = nil;
	lock((Lock*)m->lk);
	if(m->waiters > 0){
		m->waiters--;
		unlock((Lock*)m->lk);
		semrelease(&m->sem, 1);
	}else{
		m->locked = 0;
		unlock((Lock*)m->lk);
	}
	return 0;
}

int
pthread_cond_init(Cond *c, void*)
{
	memset(c, 0, sizeof *c);
	return 0;
}

int
pthread_cond_destroy(Cond*)
{
	return 0;
}

int
pthread_cond_signal(Cond *c)
{
	Thread *t;

	lock((Lock*)c->lk);
	t = c->head;
	if(t != nil){
		c->head = t->wnext;
		if(c->head == nil)
			c->tail = nil;
	}
	unlock((Lock*)c->lk);
	if(t != nil)
		semrelease(&t->wsem, 1);
	return 0;
}

int
pthread_cond_broadcast(Cond *c)
{
	Thread *t, *next;

	lock((Lock*)c->lk);
	t = c->head;
	c->head = nil;
	c->tail = nil;
	unlock((Lock*)c->lk);
	for(; t != nil; t = next){
		next = t->wnext;
		semrelease(&t->wsem, 1);
	}
	return 0;
}

/* wait on c, m let go meanwhile, up to ms (<0: no end) */
static int
condwait(Cond *c, Mutex *m, vlong ms)
{
	Thread *me, **l;
	int r, queued;

	me = self();
	me->wsem = 0;
	me->wnext = nil;
	lock((Lock*)c->lk);
	if(c->tail != nil)
		c->tail->wnext = me;
	else
		c->head = me;
	c->tail = me;
	unlock((Lock*)c->lk);
	pthread_mutex_unlock(m);
	r = 0;
	if(!__cxx_semdown(&me->wsem, ms)){
		/* the time ran out; unless a signal took it off the queue meanwhile */
		queued = 0;
		lock((Lock*)c->lk);
		for(l = &c->head; *l != nil; l = &(*l)->wnext)
			if(*l == me){
				*l = me->wnext;
				queued = 1;
				break;
			}
		if(queued){
			c->tail = nil;
			for(l = &c->head; *l != nil; l = &(*l)->wnext)
				c->tail = *l;
		}
		unlock((Lock*)c->lk);
		if(queued)
			r = Etimedout;
		else
			__cxx_semdown(&me->wsem, -1);	/* its wakeup is on the way */
	}
	pthread_mutex_lock(m);
	return r;
}

int
pthread_cond_wait(Cond *c, Mutex *m)
{
	return condwait(c, m, -1);
}

int
pthread_cond_timedwait(Cond *c, Mutex *m, Timespec *abs)
{
	vlong ms;

	ms = (abs->tv_sec*1000000000LL + abs->tv_nsec - nsec() + 999999) / 1000000;
	if(ms < 0)
		ms = 0;
	return condwait(c, m, ms);
}

int
sched_yield(void)
{
	sleep(0);
	return 0;
}

/* the machine's memory in pages, from /dev/swap's first line */
static long
physpages(void)
{
	char buf[128];
	int fd, n;

	fd = open("/dev/swap", OREAD);
	if(fd < 0)
		return -1;
	n = read(fd, buf, sizeof buf - 1);
	close(fd);
	if(n <= 0)
		return -1;
	buf[n] = 0;
	return strtoull(buf, nil, 10) / 4096;
}

/* include/unistd.h; the processors are as $NPROC says */
long
sysconf(int name)
{
	char *s;
	long n;

	if(name == Pagesize)
		return 4096;
	if(name == Physpages)
		return physpages();
	if(name == Clktck)
		return 1000;
	if(name == Iovmax)
		return 1024;
	if(name != Nprocessors)
		return -1;
	n = 1;
	if((s = getenv("NPROC")) != nil){
		n = atoi(s);
		free(s);
	}
	return n > 0 ? n : 1;
}

/*
 * Function-local statics (Itanium C++ ABI): the guard's first byte
 * says it is done, the second that a thread is constructing it; the
 * others wait for that thread.
 */
int
__cxa_guard_acquire(uvlong *g)
{
	uchar *b;

	b = (uchar*)g;
	for(;;){
		lock(&guardlk);
		if(b[0]){
			unlock(&guardlk);
			return 0;
		}
		if(!b[1]){
			b[1] = 1;
			unlock(&guardlk);
			return 1;
		}
		unlock(&guardlk);
		sleep(0);
	}
}

void
__cxa_guard_release(uvlong *g)
{
	uchar *b;

	b = (uchar*)g;
	lock(&guardlk);
	b[0] = 1;
	b[1] = 0;
	unlock(&guardlk);
}

void
__cxa_guard_abort(uvlong *g)
{
	lock(&guardlk);
	((uchar*)g)[1] = 0;
	unlock(&guardlk);
}
