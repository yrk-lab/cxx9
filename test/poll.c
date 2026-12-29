/*
 * poll and select on pipes, files and standard input, and read after
 * them; how soon a waiting poll returns, and what it costs to wait.
 * Prints a line for each and FAIL for what is wrong.
 */
#include <u.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <time.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

enum
{
	Rounds	= 2000,
	Rfproc	= 1<<4,	/* libc.h's RFPROC, RFFDG */
	Rffdg	= 1<<2,
};

extern int	rfork(int);

int	failed;

static void
check(char *what, int ok)
{
	printf("%s: %s\n", what, ok ? "ok" : "FAIL");
	if(!ok)
		failed = 1;
}

/* fd's revents after at most ms */
static int
poll1(int fd, int events, int ms)
{
	struct pollfd p;
	int n;

	p.fd = fd;
	p.events = events;
	p.revents = 0x7fff;
	n = poll(&p, 1, ms);
	if(n != (p.revents != 0))
		return -1;
	return p.revents;
}

static vlong
now(void)
{
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec*1000000LL + t.tv_nsec/1000;
}

static void
nonblock(int fd)
{
	fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
}

static void
pipes(void)
{
	char b[64];
	fd_set r;
	struct timeval tv;
	int p[2], q[2], fd, n;

	pipe(p);
	check("pipe, nothing", poll1(p[0], POLLIN, 0) == 0 && poll1(p[0], POLLIN, 30) == 0);
	check("pipe, write", poll1(p[1], POLLOUT, 0) == POLLOUT);
	check("write", write(p[1], "hello", 5) == 5);
	check("pipe, bytes", poll1(p[0], POLLIN, 5000) == POLLIN);
	check("again", poll1(p[0], POLLIN, 0) == POLLIN);
	n = 0;
	check("FIONREAD", ioctl(p[0], FIONREAD, &n) == 0 && n == 5);
	check("read, part", read(p[0], b, 2) == 2 && memcmp(b, "he", 2) == 0);
	check("the rest is there", poll1(p[0], POLLIN, 0) == POLLIN);
	check("read, rest", read(p[0], b, sizeof b) == 3 && memcmp(b, "llo", 3) == 0);
	check("nothing left", poll1(p[0], POLLIN, 30) == 0);

	/* one read ahead: the second stays in the pipe */
	write(p[1], "one", 3);
	write(p[1], "two", 3);
	check("two writes", poll1(p[0], POLLIN, 5000) == POLLIN
		&& read(p[0], b, sizeof b) == 3 && memcmp(b, "one", 3) == 0
		&& read(p[0], b, sizeof b) == 3 && memcmp(b, "two", 3) == 0);

	FD_ZERO(&r);
	FD_SET(p[0], &r);
	tv.tv_sec = 0;
	tv.tv_usec = 20000;
	check("select, nothing", select(p[0]+1, &r, 0, 0, &tv) == 0 && !FD_ISSET(p[0], &r));
	write(p[1], "x", 1);
	FD_SET(p[0], &r);
	tv.tv_sec = 5;
	check("select, bytes", select(p[0]+1, &r, 0, 0, &tv) == 1 && FD_ISSET(p[0], &r)
		&& read(p[0], b, 1) == 1 && b[0] == 'x');

	/* a dup shares what was read ahead */
	fd = dup2(p[0], 15);
	write(p[1], "dup", 3);
	check("dup", fd == 15 && poll1(p[0], POLLIN, 5000) == POLLIN
		&& read(fd, b, sizeof b) == 3 && memcmp(b, "dup", 3) == 0);
	close(fd);

	nonblock(p[0]);
	check("must not block", read(p[0], b, sizeof b) < 0 && errno == EAGAIN);
	write(p[1], "nb", 2);
	check("nor miss any", read(p[0], b, sizeof b) == 2 && memcmp(b, "nb", 2) == 0);
	check("nothing again", read(p[0], b, sizeof b) < 0 && errno == EAGAIN);
	fcntl(p[0], F_SETFL, 0);

	/* the end, after what was written just before it */
	write(p[1], "last", 4);
	close(p[1]);
	check("the end", (poll1(p[0], POLLIN, 5000) & POLLIN) != 0
		&& read(p[0], b, sizeof b) == 4 && memcmp(b, "last", 4) == 0
		&& (poll1(p[0], POLLIN, 5000) & (POLLIN|POLLHUP)) == (POLLIN|POLLHUP)
		&& read(p[0], b, sizeof b) == 0
		&& (poll1(p[0], POLLIN, 5000) & POLLHUP) != 0
		&& read(p[0], b, sizeof b) == 0);
	close(p[0]);
	check("closed", poll1(p[0], POLLIN, 0) == POLLNVAL);
	FD_ZERO(&r);
	FD_SET(p[0], &r);
	check("select, closed", select(p[0]+1, &r, 0, 0, 0) < 0 && errno == EBADF);

	/* a closed end is seen though its reader was reading */
	pipe(q);
	poll1(q[0], POLLIN, 0);
	close(q[0]);
	check("the other end", read(q[1], b, sizeof b) == 0);
	close(q[1]);
}

static void
files(void)
{
	char b[8];
	int fd;

	fd = open("/bin/rc", O_RDONLY);
	check("file", fd >= 0 && poll1(fd, POLLIN|POLLOUT, -1) == (POLLIN|POLLOUT)
		&& read(fd, b, 4) == 4 && lseek(fd, 0, 1) == 4);
	close(fd);
	fd = open("/dev/null", O_RDONLY);
	check("/dev/null", poll1(fd, POLLIN, 5000) != 0 && read(fd, b, sizeof b) == 0);
	close(fd);
	/* never ends: no more than a read is taken */
	fd = open("/dev/zero", O_RDONLY);
	b[0] = 1;
	check("/dev/zero", poll1(fd, POLLIN, 5000) == POLLIN && read(fd, b, 1) == 1 && b[0] == 0);
	close(fd);
	check("no fds", poll(0, 0, 10) == 0 && poll1(-1, POLLIN, 10) == 0);
}

/* what read and write do on a socket pair, and stdio over a pipe that was waited for */
static void
others(void)
{
	char b[64];
	FILE *f;
	int p[2];

	socketpair(AF_UNIX, SOCK_SEQPACKET, 0, p);
	check("socket, write", write(p[0], "abc", 3) == 3 && recv(p[1], b, sizeof b, 0) == 3);
	check("socket, read", send(p[0], "de", 2, 0) == 2 && poll1(p[1], POLLIN, 5000) == POLLIN
		&& read(p[1], b, sizeof b) == 2 && memcmp(b, "de", 2) == 0);
	close(p[0]);
	check("socket, the end", poll1(p[1], POLLIN, 5000) == (POLLIN|POLLHUP) && read(p[1], b, sizeof b) == 0);
	close(p[1]);

	pipe(p);
	write(p[1], "line\n", 5);
	poll1(p[0], POLLIN, 5000);
	f = fdopen(p[0], "r");
	check("fgets", f != 0 && fgets(b, sizeof b, f) != 0 && strcmp(b, "line\n") == 0);
	fclose(f);
	check("fclose", read(p[1], b, sizeof b) == 0);
	close(p[1]);
}

/* a child writes to our standard input after a while */
static void
input(void)
{
	char b[64];
	int p[2], old;

	pipe(p);
	old = dup2(0, 16);
	dup2(p[0], 0);
	close(p[0]);
	switch(rfork(Rfproc|Rffdg)){
	case -1:
		check("rfork", 0);
		return;
	case 0:
		usleep(200*1000);
		write(p[1], "typed\n", 6);
		_exit(0);
	}
	close(p[1]);
	check("stdin, nothing", poll1(0, POLLIN, 20) == 0);
	check("stdin, bytes", poll1(0, POLLIN, 5000) == POLLIN);
	check("stdin, fgets", fgets(b, sizeof b, stdin) != 0 && strcmp(b, "typed\n") == 0);
	check("stdin, the end", (poll1(0, POLLIN, 5000) & POLLHUP) != 0 && fgets(b, sizeof b, stdin) == 0);
	if(old >= 0){
		dup2(old, 0);
		close(old);
	}
}

/* a child that closes its copies leaves our readers alone */
static void
forked(void)
{
	char b[8];
	int p[2], q[2];

	pipe(p);
	pipe(q);
	poll1(p[0], POLLIN, 0);
	usleep(50*1000);
	if(rfork(Rfproc|Rffdg) == 0){
		close(p[0]);
		write(q[1], "c", 1);
		_exit(0);
	}
	read(q[0], b, 1);
	check("fork, nothing", poll1(p[0], POLLIN, 30) == 0);
	write(p[1], "f", 1);
	check("fork, bytes", poll1(p[0], POLLIN, 5000) == POLLIN && read(p[0], b, 1) == 1);
	close(p[0]);
	close(p[1]);
	close(q[0]);
	close(q[1]);
}

static void*
waiter(void *fd)
{
	return (void*)(vlong)poll1(*(int*)fd, POLLIN, 1000);
}

/* an fd closed while another thread waits for it leaves nothing to the next with its number */
static void
closed(void)
{
	pthread_t t;
	void *r;
	char b[8];
	int i, p[2], q[2], n, m;

	n = m = 0;
	for(i = 0; i < 20; i++){
		socketpair(AF_UNIX, SOCK_SEQPACKET, 0, p);
		pthread_create(&t, 0, waiter, &p[0]);
		usleep(20*1000);
		close(p[0]);
		pthread_join(t, &r);
		if((vlong)r == POLLNVAL)
			n++;
		pipe(q);
		write(q[1], "new", 3);
		if(q[0] == p[0] && poll1(q[0], POLLIN, 200) == POLLIN && read(q[0], b, sizeof b) == 3)
			m++;
		close(p[1]);
		close(q[0]);
		close(q[1]);
	}
	check("closed while waited for", n == 20);
	check("the next fd is its own", m == 20);
}

static int	ping[2], pong[2];

static void*
echo(void *sock)
{
	char b[8];
	int n;

	while(poll1(ping[1], POLLIN, -1) > 0){
		n = sock ? recv(ping[1], b, sizeof b, 0) : read(ping[1], b, sizeof b);
		if(n <= 0)
			break;
		if(sock)
			send(pong[1], b, n, 0);
		else
			write(pong[1], b, n);
	}
	return 0;
}

/* messages to another thread and back, each waited for in poll */
static void
speed(int sock)
{
	pthread_t t;
	vlong us;
	char b[8];
	int i;

	if(sock){
		socketpair(AF_UNIX, SOCK_SEQPACKET, 0, ping);
		socketpair(AF_UNIX, SOCK_SEQPACKET, 0, pong);
	}else{
		pipe(ping);
		pipe(pong);
	}
	pthread_create(&t, 0, echo, sock ? &sock : 0);
	us = now();
	for(i = 0; i < Rounds; i++){
		if(sock)
			send(ping[0], "x", 1, 0);
		else
			write(ping[0], "x", 1);
		if(poll1(pong[0], POLLIN, 5000) != POLLIN)
			break;
		if((sock ? recv(pong[0], b, sizeof b, 0) : read(pong[0], b, sizeof b)) != 1)
			break;
	}
	us = (now() - us) / Rounds;
	printf("%s there and back: %lld us\n", sock ? "socket pair" : "pipe", us);
	check("soon", i == Rounds && us < 4000);
	close(ping[0]);
	pthread_join(t, 0);
	close(ping[1]);
	close(pong[0]);
	close(pong[1]);
}

static void
timing(void)
{
	vlong us;
	int p[2];

	pipe(p);
	poll1(p[0], POLLIN, 0);
	us = now();
	poll1(p[0], POLLIN, 300);
	us = now() - us;
	check("timeout", us >= 299000 && us < 600000);
	close(p[0]);
	close(p[1]);
}

int
main(void)
{
	pipes();
	files();
	others();
	input();
	forked();
	closed();
	timing();
	speed(0);
	speed(1);
	printf("poll: %s\n", failed ? "FAIL" : "PASS");
	exit(failed);
	return 0;
}
