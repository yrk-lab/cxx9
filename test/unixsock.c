/*
 * Unix socket pairs and shared memory: messages keep their bounds, an
 * fd sent in one comes out as another that does the same, and a
 * started program reaches the memory and a socket it was sent.  Prints
 * a line for each and FAIL for what is wrong.
 */
#include <u.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <unistd.h>

enum
{
	Size	= 3*4096,
	Rfproc	= 1<<4,	/* libc.h's RFPROC, RFFDG */
	Rffdg	= 1<<2,
};

extern int	rfork(int);
extern int	execvp(char*, char**);

int	failed;

static void
check(char *what, int ok)
{
	printf("%s: %s\n", what, ok ? "ok" : "FAIL");
	if(!ok)
		failed = 1;
}

/* sends b and, when fd is not -1, fd */
static int
sendfd(int s, char *b, int fd)
{
	struct msghdr m;
	struct iovec v;
	char c[CMSG_SPACE(sizeof(int))];
	struct cmsghdr *h;

	memset(&m, 0, sizeof m);
	v.iov_base = b;
	v.iov_len = strlen(b);
	m.msg_iov = &v;
	m.msg_iovlen = 1;
	if(fd >= 0){
		m.msg_control = c;
		m.msg_controllen = sizeof c;
		h = CMSG_FIRSTHDR(&m);
		h->cmsg_level = SOL_SOCKET;
		h->cmsg_type = SCM_RIGHTS;
		h->cmsg_len = CMSG_LEN(sizeof(int));
		memcpy(CMSG_DATA(h), &fd, sizeof fd);
	}
	return sendmsg(s, &m, 0);
}

/* receives into b, of n, and an fd if one came */
static int
recvfd(int s, char *b, int n, int *fd)
{
	struct msghdr m;
	struct iovec v;
	char c[CMSG_SPACE(4*sizeof(int))];
	struct cmsghdr *h;
	int r;

	memset(&m, 0, sizeof m);
	v.iov_base = b;
	v.iov_len = n - 1;
	m.msg_iov = &v;
	m.msg_iovlen = 1;
	m.msg_control = c;
	m.msg_controllen = sizeof c;
	*fd = -1;
	if((r = recvmsg(s, &m, 0)) < 0)
		return r;
	b[r] = 0;
	if((h = CMSG_FIRSTHDR(&m)) != 0 && h->cmsg_type == SCM_RIGHTS
	&& h->cmsg_len == CMSG_LEN(sizeof(int)))
		memcpy(fd, CMSG_DATA(h), sizeof(int));
	return r;
}

/* the started program: maps the memory, answers on the socket */
static int
child(int s)
{
	char b[64], *p;
	int shm, sock;

	if(recvfd(s, b, sizeof b, &shm) < 0 || shm < 0)
		return 1;
	if((p = mmap(0, Size, PROT_READ|PROT_WRITE, MAP_SHARED, shm, 0)) == MAP_FAILED)
		return 2;
	if(strcmp(p, "parent") != 0)
		return 3;
	strcpy(p, "child");
	munmap(p, Size);
	close(shm);
	if(recvfd(s, b, sizeof b, &sock) < 0 || sock < 0)
		return 4;
	if(send(sock, "pong", 4, 0) != 4)
		return 5;
	close(sock);
	return 0;
}

int
main(int argc, char **argv)
{
	char b[64], fdname[16], *p, *q, *args[4];
	int a[2], c[2], k[2], shm, fd, n;

	if(argc == 3 && strcmp(argv[1], "child") == 0)
		return child(atoi(argv[2]));

	check("socketpair", socketpair(AF_UNIX, SOCK_SEQPACKET|SOCK_CLOEXEC, 0, a) == 0);
	check("bounds", send(a[0], "x", 1, 0) == 1 && send(a[0], "yy", 2, 0) == 2
		&& recv(a[1], b, sizeof b, 0) == 1 && recv(a[1], b, sizeof b, 0) == 2
		&& memcmp(b, "yy", 2) == 0);
	fcntl(a[1], F_SETFL, O_NONBLOCK);
	check("nothing", recv(a[1], b, sizeof b, 0) < 0 && errno == EAGAIN);
	fcntl(a[1], F_SETFL, 0);

	shm = shm_open("/t", O_CREAT|O_RDWR, 0600);
	check("shm_open", shm >= 0 && ftruncate(shm, Size) == 0);
	p = mmap(0, Size, PROT_READ|PROT_WRITE, MAP_SHARED, shm, 0);
	check("mmap", p != MAP_FAILED);
	strcpy(p, "shared");
	check("send shm", sendfd(a[0], "m", shm) == 1);
	check("recv shm", recvfd(a[1], b, sizeof b, &fd) == 1 && fd >= 0 && fd != shm);
	q = mmap(0, Size, PROT_READ, MAP_SHARED, fd, 0);
	check("same memory", q == p && strcmp(q, "shared") == 0);
	munmap(q, Size);
	close(fd);
	fd = fcntl(shm, F_DUPFD_CLOEXEC, 0);
	check("dup shm", fd >= 0 && mmap(0, Size, PROT_READ, MAP_SHARED, fd, 0) == p);
	munmap(p, Size);
	close(fd);

	check("socketpair 2", socketpair(AF_UNIX, SOCK_SEQPACKET, 0, c) == 0);
	check("send socket", sendfd(a[0], "s", c[1]) == 1);
	check("recv socket", recvfd(a[1], b, sizeof b, &fd) == 1 && fd >= 0);
	close(c[1]);
	check("through it", send(c[0], "ping", 4, 0) == 4 && recv(fd, b, sizeof b, 0) == 4
		&& memcmp(b, "ping", 4) == 0);
	close(fd);
	close(c[0]);

	/* a started program, sent the memory and a socket over its own */
	strcpy(p = mmap(0, Size, PROT_READ|PROT_WRITE, MAP_SHARED, shm, 0), "parent");
	socketpair(AF_UNIX, SOCK_SEQPACKET, 0, c);
	socketpair(AF_UNIX, SOCK_SEQPACKET, 0, k);
	snprintf(fdname, sizeof fdname, "%d", k[1]);
	args[0] = argv[0];
	args[1] = "child";
	args[2] = fdname;
	args[3] = 0;
	switch(rfork(Rfproc|Rffdg)){
	case -1:
		check("rfork", 0);
		return 1;
	case 0:
		execvp(argv[0], args);
		exit(9);
	}
	close(k[1]);
	check("send to child", sendfd(k[0], "m", shm) == 1 && sendfd(k[0], "s", c[1]) == 1);
	close(c[1]);
	n = recv(c[0], b, sizeof b, 0);
	check("child's answer", n == 4 && memcmp(b, "pong", 4) == 0);
	check("child's write", strcmp(p, "child") == 0);
	check("child closed", recv(c[0], b, sizeof b, 0) == 0);
	munmap(p, Size);
	close(shm);
	close(k[0]);
	close(a[0]);
	close(a[1]);
	return failed;
}
