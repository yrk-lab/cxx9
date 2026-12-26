/*
 * The POSIX calls libc++ does not use itself, so its tests don't reach
 * them: a thread's stack size and place, its process, semaphores,
 * getrusage.  Prints a line for each and FAIL for what is wrong.
 */
#include <u.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/time.h>
#include <sys/resource.h>

enum
{
	Big	= 32*1024*1024,
	Small	= 64*1024,
	Deep	= 24*1024*1024,
	N	= 1000,
};

int	failed;
sem_t	started, nitems, nspaces;
int	ring[4];
int	whoami;

static void
check(char *what, int ok)
{
	printf("%s: %s\n", what, ok ? "ok" : "FAIL");
	if(!ok)
		failed = 1;
}

/* the thread's own idea of its stack: a local is in it */
static int
inside(pthread_t t, size_t want)
{
	pthread_attr_t a;
	void *stk;
	size_t size;
	char here;

	if(pthread_getattr_np(t, &a) != 0)
		return 0;
	pthread_attr_getstack(&a, &stk, &size);
	pthread_attr_destroy(&a);
	return size == want && &here > (char*)stk && &here < (char*)stk + size;
}

/* touches about n bytes of stack */
static int
dig(int n)
{
	char buf[4096];

	memset(buf, n, sizeof buf);
	if(n <= 0)
		return buf[0];
	return dig(n - (int)sizeof buf) + buf[1] - buf[2];
}

static void*
onstack(void *want)
{
	size_t size;

	size = *(size_t*)want;
	if(!inside(pthread_self(), size))
		return "bounds";
	if(size == Big)
		dig(Deep);
	return NULL;
}

static int
withsize(size_t size)
{
	pthread_attr_t a;
	pthread_t t;
	void *r;

	pthread_attr_init(&a);
	if(size != 0 && pthread_attr_setstacksize(&a, size) != 0)
		return 0;
	if(size == 0)
		size = 4*1024*1024;
	if(pthread_create(&t, &a, onstack, &size) != 0)
		return 0;
	pthread_attr_destroy(&a);
	return pthread_join(t, &r) == 0 && r == NULL;
}

/* says who it is, then waits to be looked at */
static void*
waiter(void *stop)
{
	whoami = pthread_gettid_np(pthread_self());
	sem_post(&started);
	sem_wait(stop);
	return NULL;
}

static void
others(void)
{
	pthread_attr_t a;
	pthread_t t;
	sem_t stop;
	void *stk;
	size_t size;

	sem_init(&started, 0, 0);
	sem_init(&stop, 0, 0);
	pthread_create(&t, NULL, waiter, &stop);
	sem_wait(&started);
	check("another thread's process", pthread_gettid_np(t) == whoami
		&& whoami != pthread_gettid_np(pthread_self()));
	size = 0;
	if(pthread_getattr_np(t, &a) == 0)
		pthread_attr_getstack(&a, &stk, &size);
	check("another thread's stack", size == 4*1024*1024
		&& ((char*)&size < (char*)stk || (char*)&size >= (char*)stk + size));
	sem_post(&stop);
	pthread_join(t, NULL);
}

/* a thread's locals are its own after the one that started it is gone */
static sem_t	inner;

static void*
second(void *v)
{
	char buf[4096];
	int i;

	memset(buf, 'x', sizeof buf);
	sem_post(&started);
	sem_wait(&inner);
	for(i = 0; i < sizeof buf; i++)
		if(buf[i] != 'x')
			return "changed";
	return v;
}

static void*
first(void *t)
{
	if(pthread_create(t, NULL, second, NULL) != 0)
		return "no second";
	sem_wait(&started);
	return NULL;
}

static void
nested(void)
{
	enum { Procstack = 4*1024*1024 };
	struct timespec ts;
	pthread_t a, b;
	void *r, *p;

	sem_init(&started, 0, 0);
	sem_init(&inner, 0, 0);
	pthread_create(&a, NULL, first, &b);
	pthread_join(a, &r);
	if(r != NULL){
		check("a thread's thread", 0);
		return;
	}
	ts.tv_sec = 0;
	ts.tv_nsec = 100000000;
	nanosleep(&ts, NULL);	/* the first's stack is freed after join sees it end */
	p = malloc(Procstack);
	memset(p, 0, Procstack);
	sem_post(&inner);
	pthread_join(b, &r);
	free(p);
	check("a thread's thread", r == NULL);
}

static void*
producer(void *v)
{
	int i;

	for(i = 1; i <= N; i++){
		sem_wait(&nspaces);
		ring[i%4] = i;
		sem_post(&nitems);
	}
	return v;
}

static void
semaphores(void)
{
	struct timespec ts;
	struct timeval a, b;
	pthread_t t;
	sem_t s;
	int i, n, ok;
	long long ms;

	sem_init(&nitems, 0, 0);
	sem_init(&nspaces, 0, 4);
	pthread_create(&t, NULL, producer, NULL);
	ok = 1;
	for(i = 1; i <= N; i++){
		sem_wait(&nitems);
		if(ring[i%4] != i)
			ok = 0;
		sem_post(&nspaces);
	}
	pthread_join(t, NULL);
	check("producer and consumer", ok);

	sem_init(&s, 0, 1);
	ok = sem_trywait(&s) == 0;
	errno = 0;
	ok = ok && sem_trywait(&s) == -1 && errno == EAGAIN;
	sem_getvalue(&s, &n);
	check("trywait", ok && n == 0);

	gettimeofday(&a, NULL);
	ts.tv_sec = a.tv_sec;
	ts.tv_nsec = a.tv_usec*1000 + 200000000;
	if(ts.tv_nsec >= 1000000000){
		ts.tv_sec++;
		ts.tv_nsec -= 1000000000;
	}
	errno = 0;
	ok = sem_timedwait(&s, &ts) == -1 && errno == ETIMEDOUT;
	gettimeofday(&b, NULL);
	ms = (b.tv_sec - a.tv_sec)*1000 + (b.tv_usec - a.tv_usec)/1000;
	check("timedwait times out", ok && ms >= 190 && ms < 5000);
	sem_post(&s);
	check("timedwait", sem_timedwait(&s, &ts) == 0);
}

static void
usage(void)
{
	struct rusage a, b;
	struct rlimit l;
	volatile unsigned int x;
	int i;

	getrusage(RUSAGE_SELF, &a);
	x = 1;
	do{
		for(i = 0; i < 10000000; i++)
			x = x*3 + 1;
		getrusage(RUSAGE_SELF, &b);
	}while(b.ru_utime.tv_sec == a.ru_utime.tv_sec
		&& b.ru_utime.tv_usec == a.ru_utime.tv_usec);
	check("getrusage", b.ru_utime.tv_sec >= a.ru_utime.tv_sec
		&& b.ru_utime.tv_usec < 1000000);
	check("getrlimit", getrlimit(RLIMIT_STACK, &l) == 0
		&& l.rlim_cur == RLIM_INFINITY);
}

int
main(void)
{
	pthread_attr_t a;

	check("main's stack", inside(pthread_self(), 16*1024*1024));
	check("default stack", withsize(0));
	check("small stack", withsize(Small));
	check("big stack", withsize(Big));
	pthread_attr_init(&a);
	check("too small a stack", pthread_attr_setstacksize(&a, 100) == EINVAL);
	others();
	nested();
	semaphores();
	usage();
	printf("threads: %s\n", failed ? "FAIL" : "PASS");
	return failed;
}
