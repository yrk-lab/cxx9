/*
 * signal.h: the notes a program can be sent are its signals.  An
 * interrupt (the Del key's, or written to /proc/n/note, perhaps with a
 * newline) is SIGINT, a hangup SIGHUP, a write on a closed pipe
 * SIGPIPE.  The handler that the program set runs from the note
 * handler; SIG_IGN ignores the note.  Other signals come only from
 * raise.
 *
 * With neither, or for any other note, the note does what it always
 * does to a process, and the program's other processes are killed
 * first, as they are when it exits (proc.c), but not for kill, which is
 * what they are sent.  In a program of libthread's the processes and
 * their notes are libthread's: there only raise calls a handler.
 */
#include <u.h>
#include <libc.h>
#include "cxx.h"

typedef void (*Sigfn)(int);
typedef struct Sigset Sigset;
typedef struct Sigaction Sigaction;

enum
{
	Sighup	= 1,
	Sigint	= 2,
	Sigabrt	= 6,
	Sigpipe	= 13,
	Nsig	= 32,
	Einval	= 22,
};

#define	SIGDFL	((Sigfn)0)
#define	SIGIGN	((Sigfn)1)
#define	SIGERR	((Sigfn)-1)

/* include/signal.h's */
struct Sigset
{
	uvlong	val[16];
};

struct Sigaction
{
	Sigfn	handler;
	Sigset	mask;
	int	flags;
	void	(*restorer)(void);
};

extern int	*__errno(void);
static Sigfn	handlers[Nsig];

Sigfn
signal(int sig, Sigfn f)
{
	Sigfn old;

	if(sig <= 0 || sig >= Nsig || f == SIGERR){
		*__errno() = Einval;
		return SIGERR;
	}
	old = handlers[sig];
	handlers[sig] = f;
	return old;
}

int
raise(int sig)
{
	char buf[32];
	Sigfn f;

	if(sig <= 0 || sig >= Nsig)
		return -1;
	f = handlers[sig];
	if(f == SIGIGN)
		return 0;
	if(f == SIGDFL){
		if(sig == Sigabrt)
			abort();
		snprint(buf, sizeof buf, "signal %d", sig);
		_exits(buf);
	}
	handlers[sig] = SIGDFL;
	(*f)(sig);
	return 0;
}

/* note is name, or name and a newline */
static int
noteis(char *note, char *name)
{
	int n;

	n = strlen(name);
	return strncmp(note, name, n) == 0 && (note[n] == 0 || strcmp(note+n, "\n") == 0);
}

int	(*__cxx_faulted)(char*);

static int
notesig(void*, char *note)
{
	Sigfn f;
	int sig;

	if(noteis(note, "kill"))
		return 0;
	if(strncmp(note, "cxx9: ", 6) == 0)	/* the runtime's own: rt/net.c */
		return 1;
	if(__cxx_faulted != nil && (*__cxx_faulted)(note))
		return 1;
	f = SIGDFL;
	sig = 0;
	if(noteis(note, "interrupt"))
		sig = Sigint;
	else if(noteis(note, "hangup"))
		sig = Sighup;
	else if(strncmp(note, "sys: write on closed pipe", 25) == 0)
		sig = Sigpipe;
	if(sig != 0)
		f = handlers[sig];
	if(f == SIGDFL){
		__cxx_killkin();
		return 0;
	}
	if(f != SIGIGN)
		(*f)(sig);
	return 1;
}

/* before the first fork, so that every process has the handler */
void
__cxx_noteinit(void)
{
	atnotify(notesig, 1);
}

/* a mask is kept, but blocks nothing */
int
sigemptyset(Sigset *s)
{
	memset(s, 0, sizeof *s);
	return 0;
}

int
sigfillset(Sigset *s)
{
	memset(s, 0xff, sizeof *s);
	return 0;
}

int
sigaddset(Sigset *s, int sig)
{
	if(sig <= 0 || sig > 64*nelem(s->val)){
		*__errno() = Einval;
		return -1;
	}
	s->val[(sig-1)/64] |= 1ULL<<(sig-1)%64;
	return 0;
}

int
sigdelset(Sigset *s, int sig)
{
	if(sig <= 0 || sig > 64*nelem(s->val)){
		*__errno() = Einval;
		return -1;
	}
	s->val[(sig-1)/64] &= ~(1ULL<<(sig-1)%64);
	return 0;
}

int
sigprocmask(int, Sigset*, Sigset *old)
{
	if(old != nil)
		memset(old, 0, sizeof *old);
	return 0;
}

int
sigaction(int sig, Sigaction *a, Sigaction *old)
{
	if(sig <= 0 || sig >= Nsig){
		*__errno() = Einval;
		return -1;
	}
	if(old != nil){
		memset(old, 0, sizeof *old);
		old->handler = handlers[sig];
	}
	if(a != nil)
		handlers[sig] = a->handler;
	return 0;
}

static char *names[Nsig] = {
[1]	"hangup",
[2]	"interrupt",
[3]	"quit",
[4]	"illegal instruction",
[6]	"abort",
[7]	"bus error",
[8]	"floating point exception",
[11]	"segmentation fault",
[13]	"write on closed pipe",
[14]	"alarm",
[15]	"terminated",
[17]	"child exited",
};

char*
strsignal(int sig)
{
	if(sig <= 0 || sig >= Nsig || names[sig] == nil)
		return "unknown signal";
	return names[sig];
}
