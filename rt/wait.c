/*
 * POSIX wait and waitpid (include/sys/wait.h) over wait(2).  libc has
 * both names, so these are __cxx_wait and __cxx_waitpid.  A child's exit
 * string becomes its status: none is 0, a number is that exit status,
 * an interrupt note SIGINT, anything else exit status 1.  The
 * statuses of children not asked for yet are kept.
 */
#include <u.h>
#include <libc.h>

enum
{
	Echild	= 10,	/* include/errno.h */
	Wnohang	= 1,	/* include/sys/wait.h */
	Sigint	= 2,
};

typedef struct Done Done;
struct Done
{
	int	pid;
	int	status;
	Done	*next;
};

extern int	*__errno(void);

static Lock	lk;
static Done	*done;

static int
status(char *msg)
{
	char *p;

	if(msg[0] == 0)
		return 0;
	p = strstr(msg, ": ");	/* after "name pid" */
	p = p != nil ? p+2 : msg;
	if(*p >= '0' && *p <= '9' && strspn(p, "0123456789") == strlen(p))
		return (atoi(p) & 0xff) << 8;
	if(strstr(p, "interrupt") != nil)
		return Sigint;
	return 1 << 8;
}

/* a kept status of pid's, or of any child if pid <= 0 */
static int
kept(int pid, int *st)
{
	Done **l, *d;

	lock(&lk);
	for(l = &done; (d = *l) != nil; l = &d->next)
		if(pid <= 0 || d->pid == pid){
			*l = d->next;
			unlock(&lk);
			pid = d->pid;
			if(st != nil)
				*st = d->status;
			free(d);
			return pid;
		}
	unlock(&lk);
	return 0;
}

static void
keep(int pid, int st)
{
	Done *d;

	d = malloc(sizeof *d);
	if(d == nil)
		return;
	d->pid = pid;
	d->status = st;
	lock(&lk);
	d->next = done;
	done = d;
	unlock(&lk);
}

/* whether pid is still running: an exited child's /proc is gone */
static int
running(int pid)
{
	char buf[32];

	snprint(buf, sizeof buf, "/proc/%d/status", pid);
	return access(buf, AEXIST) == 0;
}

int
__cxx_waitpid(int pid, int *st, int opt)
{
	Waitmsg *w;
	int r, s;

	if((r = kept(pid, st)) != 0)
		return r;
	if(opt & Wnohang)
		if(pid <= 0 || running(pid))
			return 0;
	for(;;){
		w = wait();
		if(w == nil){
			*__errno() = Echild;
			return -1;
		}
		r = w->pid;
		s = status(w->msg);
		free(w);
		if(pid <= 0 || r == pid)
			break;
		keep(r, s);
	}
	if(st != nil)
		*st = s;
	return r;
}

int
__cxx_wait(int *st)
{
	return __cxx_waitpid(-1, st, 0);
}
