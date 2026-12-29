/*
 * What programs written for Unix ask of the system besides files
 * (posix.c): the user, the machine, processes, shared libraries.  There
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
	exec(file, argv);
	return seterrno(Enoent);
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
