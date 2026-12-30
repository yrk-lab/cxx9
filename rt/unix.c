/*
 * What programs written for Unix ask of the system besides files
 * (posix.c): the user, the machine, the environment, processes, their
 * times, shared libraries.  There
 * are none of the last, and users have names, not numbers.
 */
#include <u.h>
#include <libc.h>
#include "cxx.h"

enum
{
	Eperm	= 1,
	Enoent	= 2,
	Eintr	= 4,
	Einval	= 22,
	Enosys	= 38,
};

/* include/pwd.h */
typedef struct Passwd Passwd;
struct Passwd
{
	char	*name;
	char	*passwd;
	uint	uid;
	uint	gid;
	char	*gecos;
	char	*dir;
	char	*shell;
};

/* include/sys/utsname.h */
typedef struct Utsname Utsname;
struct Utsname
{
	char	sysname[65];
	char	nodename[65];
	char	release[65];
	char	version[65];
	char	machine[65];
	char	domainname[65];
};

extern int	*__errno(void);
extern int	__cxx_fddup(int, int);	/* rt/net.c */
extern int	closesocket(int);
extern void	__cxx_seterrno(void);	/* rt/posix.c */

static void	closeonexec(void);

static int
seterrno(int e)
{
	*__errno() = e;
	return -1;
}

uint
getuid(void)
{
	return 0;
}

/* the user who runs the program, whatever the number */
Passwd*
getpwuid(uint)
{
	static Passwd pw;
	static char home[256];
	char *h;

	h = getenv("home");
	strecpy(home, home + sizeof home, h != nil ? h : "/");
	free(h);
	pw.name = getuser();
	pw.passwd = "";
	pw.gecos = pw.name;
	pw.dir = home;
	pw.shell = "/bin/rc";
	return &pw;
}

int
uname(Utsname *u)
{
	char *s;

	memset(u, 0, sizeof *u);
	strcpy(u->sysname, "Plan 9");
	s = sysname();
	strecpy(u->nodename, u->nodename + sizeof u->nodename, s != nil ? s : "");
	strcpy(u->release, "4");
	s = getenv("cputype");
	strecpy(u->machine, u->machine + sizeof u->machine, s != nil ? s : "");
	free(s);
	return 0;
}

/* dup(2) has two arguments: unistd.h's.  A socket's dup names it too */
int
__cxx_dup(int fd)
{
	int nfd;

	if((nfd = dup(fd, -1)) < 0)
		return seterrno(Einval);
	return __cxx_fddup(fd, nfd);
}

int
dup2(int fd, int nfd)
{
	if(fd == nfd)
		return nfd;
	closesocket(nfd);
	if(dup(fd, nfd) < 0)
		return seterrno(Einval);
	return __cxx_fddup(fd, nfd);
}

/* a process of its own already has what a session gives */
int
setsid(void)
{
	rfork(RFNOTEG);
	return getpid();
}

int
execvp(char *file, char **argv)
{
	char buf[256];

	if(strchr(file, '/') == nil){
		snprint(buf, sizeof buf, "/bin/%s", file);
		file = buf;
	}
	closeonexec();
	exec(file, argv);
	return seterrno(Enoent);
}

/*
 * Close-on-exec set after a file is open (fcntl's F_SETFD): Plan 9 has
 * it only at open (OCEXEC), so exec closes these itself.  The file is
 * remembered, so that a later file with the same number is not closed.
 */
typedef struct Cloexec Cloexec;
struct Cloexec
{
	int	set;
	ushort	type;
	uint	dev;
	uvlong	path;
};

enum
{
	Nfd	= 1024,		/* include/sys/select.h: FD_SETSIZE */
};

static Lock	cloexeclk;
static Cloexec	cloexec[Nfd];

static int
samefile(int fd, Cloexec *c)
{
	Dir *d;
	int r;

	d = dirfstat(fd);
	if(d == nil)
		return 0;
	r = d->type == c->type && d->dev == c->dev && d->qid.path == c->path;
	free(d);
	return r;
}

/* rt/net.c: fcntl */
void
__cxx_setcloexec(int fd, int on)
{
	Dir *d;

	if(fd < 0 || fd >= Nfd)
		return;
	lock(&cloexeclk);
	cloexec[fd].set = 0;
	if(on && (d = dirfstat(fd)) != nil){
		cloexec[fd].set = 1;
		cloexec[fd].type = d->type;
		cloexec[fd].dev = d->dev;
		cloexec[fd].path = d->qid.path;
		free(d);
	}
	unlock(&cloexeclk);
}

int
__cxx_getcloexec(int fd)
{
	int r;

	if(fd < 0 || fd >= Nfd)
		return 0;
	lock(&cloexeclk);
	r = cloexec[fd].set && samefile(fd, &cloexec[fd]);
	unlock(&cloexeclk);
	return r;
}

static void
closeonexec(void)
{
	int fd;

	lock(&cloexeclk);
	for(fd = 0; fd < Nfd; fd++)
		if(cloexec[fd].set && samefile(fd, &cloexec[fd]))
			close(fd);
	unlock(&cloexeclk);
}

int
execv(char *file, char **argv)
{
	closeonexec();
	exec(file, argv);
	__cxx_seterrno();
	return -1;
}

/*
 * The environment becomes envp's alone (a new environment group), even
 * if exec then fails: it is for a forked child.  1 bytes in a value
 * are rc's list separators again (rt/env.c).
 */
int
execve(char *file, char **argv, char **envp)
{
	char *s, *v, *p;
	int fd;

	rfork(RFCENVG);
	for(; envp != nil && *envp != nil; envp++){
		v = strchr(*envp, '=');
		if(v == nil || v == *envp)
			continue;
		s = smprint("/env/%.*s", (int)(v - *envp), *envp);
		if(s == nil)
			continue;
		v = strdup(v+1);
		fd = create(s, OWRITE, 0666);
		free(s);
		if(v != nil && fd >= 0){
			for(p = v; *p != 0; p++)
				if(*p == 1)
					*p = 0;
			write(fd, v, p - v);
		}
		if(fd >= 0)
			close(fd);
		free(v);
	}
	closeonexec();
	exec(file, argv);
	__cxx_seterrno();
	return -1;
}

/* kept and given back, not applied: Plan 9 has no umask */
static uint	mask = 022;

uint
umask(uint m)
{
	uint old;

	old = mask;
	mask = m & 0777;
	return old;
}

void
_exit(int status)
{
	extern void _Exit(int);

	_Exit(status);
}

void*
dlopen(char*, int)
{
	return nil;
}

void*
dlsym(void*, char*)
{
	return nil;
}

int
dlclose(void*)
{
	return -1;
}

char*
dlerror(void)
{
	return "no shared libraries on Plan 9";
}

/* unistd.h: sleep in seconds; libc's sleep takes milliseconds */
uint
__cxx_sleep(uint s)
{
	sleep(s*1000);
	return 0;
}

int
usleep(uint us)
{
	sleep((us + 999) / 1000);
	return 0;
}

/* wait for a note */
int
pause(void)
{
	while(sleep(1000000) == 0)
		;
	return seterrno(Eintr);
}

int
gethostname(char *name, usize n)
{
	char *s;

	if(n == 0)
		return -1;
	s = sysname();
	if(s == nil)
		s = "plan9";
	strncpy(name, s, n);
	name[n-1] = 0;
	return 0;
}

uint geteuid(void) { return 0; }
uint getgid(void) { return 0; }
uint getegid(void) { return 0; }

int
getpagesize(void)
{
	return 4096;
}

/* a write is the file server's when it returns */
int
fsync(int)
{
	return 0;
}

int
fdatasync(int)
{
	return 0;
}

/* a file's owner is its file server's to set */
int
fchown(int, uint, uint)
{
	return seterrno(Eperm);
}

/* sys/file.h: there are no locks */
int
flock(int, int)
{
	return 0;
}

/* include/stdlib.h: the environment is /env */
int
setenv(char *name, char *val, int overwrite)
{
	char *s;

	if(name == nil || *name == 0 || strchr(name, '=') != nil)
		return seterrno(Einval);
	if(!overwrite && (s = getenv(name)) != nil){
		free(s);
		return 0;
	}
	if(putenv(name, val) < 0)
		return seterrno(Einval);
	return 0;
}

int
unsetenv(char *name)
{
	char buf[256];

	if(name == nil || *name == 0 || strchr(name, '=') != nil)
		return seterrno(Einval);
	snprint(buf, sizeof buf, "/env/%s", name);
	remove(buf);
	return 0;
}

/* include/sys/times.h, in milliseconds */
long
__cxx_times(long *t)
{
	return times(t);
}
