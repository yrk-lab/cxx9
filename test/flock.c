/*
 * fcntl's locks: a program's lock keeps another program out, which
 * F_GETLK sees, until it is unlocked.  Prints a line for each and FAIL
 * for what is wrong.
 */
#include <u.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

enum
{
	Rfproc	= 1<<4,	/* libc.h's RFPROC, RFFDG */
	Rffdg	= 1<<2,
};

extern int	rfork(int);
extern int	execvp(char*, char**);
extern int	waitpid(void);	/* Plan 9's */

int	failed;

static void
check(char *what, int ok)
{
	printf("%s: %s\n", what, ok ? "ok" : "FAIL");
	if(!ok)
		failed = 1;
}

static int
setlk(int fd, int type, long long start, long long len)
{
	struct flock f;

	memset(&f, 0, sizeof f);
	f.l_type = type;
	f.l_start = start;
	f.l_len = len;
	return fcntl(fd, F_SETLK, &f);
}

static int
getlk(int fd)
{
	struct flock f;

	memset(&f, 0, sizeof f);
	f.l_type = F_WRLCK;
	if(fcntl(fd, F_GETLK, &f) < 0)
		return -1;
	return f.l_type;
}

/* another program: what it finds when the parent holds the lock or not */
static int
child(char *file, int held)
{
	int fd;

	fd = open(file, O_RDWR);
	if(held){
		check("other's lock refused", setlk(fd, F_RDLCK, 0, 1) < 0 && errno == EAGAIN);
		check("other sees the lock", getlk(fd) == F_WRLCK);
	}else{
		check("other's lock", setlk(fd, F_WRLCK, 0, 0) == 0);
		check("other unlocks", setlk(fd, F_UNLCK, 0, 0) == 0);
	}
	return failed;
}

static void
run(char *argv0, char *file, char *held)
{
	char *args[5];

	args[0] = argv0;
	args[1] = "child";
	args[2] = file;
	args[3] = held;
	args[4] = 0;
	fflush(stdout);
	switch(rfork(Rfproc|Rffdg)){
	case -1:
		check("rfork", 0);
		return;
	case 0:
		execvp(argv0, args);
		exit(9);
	}
	waitpid();
}

int
main(int argc, char **argv)
{
	char file[64], lfile[64];
	int fd;

	if(argc == 4 && strcmp(argv[1], "child") == 0)
		return child(argv[2], atoi(argv[3]));
	snprintf(file, sizeof file, "/tmp/flock.%d", getpid());
	snprintf(lfile, sizeof lfile, "/tmp/L.flock.%d", getpid());
	fd = open(file, O_RDWR|O_CREAT, 0666);
	check("open", fd >= 0);
	check("lock", setlk(fd, F_RDLCK, 100, 1) == 0);
	check("another range", setlk(fd, F_WRLCK, 200, 10) == 0);
	check("own lock unseen", getlk(fd) == F_UNLCK);
	run(argv[0], file, "1");
	check("one range unlocked", setlk(fd, F_UNLCK, 100, 1) == 0);
	run(argv[0], file, "1");
	check("all unlocked", setlk(fd, F_UNLCK, 0, 0) == 0);
	run(argv[0], file, "0");
	close(fd);
	unlink(file);
	unlink(lfile);
	return failed;
}
