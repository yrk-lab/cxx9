/*
 * Sockets over the machine's own /net: a server and its clients in one
 * program, one that waits in connect and one that does not.  Prints a
 * line for each and FAIL for what is wrong.
 */
#include <u.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <netdb.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

enum
{
	Port	= 17099,
	Big	= 300000,
};

int	failed;

static void
check(char *what, int ok)
{
	printf("%s: %s\n", what, ok ? "ok" : "FAIL");
	if(!ok)
		failed = 1;
}

/* waits at most ms for fd to be readable or, with w, writable */
static int
ready(int fd, int w, int ms)
{
	struct timeval tv;
	fd_set s;

	FD_ZERO(&s);
	FD_SET(fd, &s);
	tv.tv_sec = ms/1000;
	tv.tv_usec = ms%1000*1000;
	return select(fd+1, w ? 0 : &s, w ? &s : 0, 0, &tv) == 1 && FD_ISSET(fd, &s);
}

static void
nonblock(int fd)
{
	fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
}

/* all of n bytes, or fewer at the end */
static int
recvall(int fd, char *p, int n)
{
	int m, r;

	for(m = 0; m < n; m += r)
		if((r = recv(fd, p+m, n-m, 0)) <= 0)
			break;
	return m;
}

static int
server(void)
{
	struct sockaddr_in a;
	int fd;

	fd = socket(AF_INET, SOCK_STREAM, 0);
	memset(&a, 0, sizeof a);
	a.sin_family = AF_INET;
	a.sin_port = htons(Port);
	a.sin_addr.s_addr = INADDR_ANY;
	if(fd < 0 || bind(fd, (struct sockaddr*)&a, sizeof a) < 0 || listen(fd, 5) < 0)
		return -1;
	nonblock(fd);
	return fd;
}

int
main(void)
{
	struct sockaddr_storage from;
	struct addrinfo *ai;
	socklen_t n;
	char buf[100], *big, *got;
	int srv, c, s, i, q;

	check("AF_INET6 refused", socket(AF_INET6, SOCK_STREAM, 0) < 0 && errno == EAFNOSUPPORT);
	srv = server();
	check("listen", srv >= 0);
	n = sizeof from;
	check("accept, nobody yet", accept(srv, (struct sockaddr*)&from, &n) < 0 && errno == EAGAIN);
	check("select, nobody yet", !ready(srv, 0, 50));

	check("getaddrinfo", getaddrinfo("127.0.0.1", "17099", 0, &ai) == 0
		&& ai->ai_family == AF_INET && ai->ai_addrlen == sizeof(struct sockaddr_in)
		&& ((struct sockaddr_in*)ai->ai_addr)->sin_port == htons(Port)
		&& ((struct sockaddr_in*)ai->ai_addr)->sin_addr.s_addr == htonl(0x7f000001));

	/* a connect that waits */
	c = socket(AF_INET, SOCK_STREAM, 0);
	check("connect", connect(c, ai->ai_addr, ai->ai_addrlen) == 0);
	check("select, a call", ready(srv, 0, 5000));
	n = sizeof from;
	s = accept(srv, (struct sockaddr*)&from, &n);
	check("accept", s >= 0 && n == sizeof(struct sockaddr_in) && from.ss_family == AF_INET
		&& ((struct sockaddr_in*)&from)->sin_addr.s_addr == htonl(0x7f000001));
	check("send", send(c, "hello", 5, MSG_NOSIGNAL) == 5);
	check("select, bytes", ready(s, 0, 5000));
	q = 0;
	check("FIONREAD", ioctl(s, FIONREAD, &q) == 0 && q == 5);
	check("recv", recv(s, buf, sizeof buf, 0) == 5 && memcmp(buf, "hello", 5) == 0);
	nonblock(s);
	check("recv, nothing", recv(s, buf, sizeof buf, 0) < 0 && errno == EAGAIN);

	/* more than one read's worth */
	big = malloc(Big);
	got = malloc(Big);
	for(i = 0; i < Big; i++)
		big[i] = i*7 + i/251;
	check("send, big", send(s, big, Big, 0) == Big);
	check("recv, big", recvall(c, got, Big) == Big && memcmp(big, got, Big) == 0);

	/* the end, after what was sent just before it */
	send(c, big, Big, 0);
	check("close", close(c) == 0);
	fcntl(s, F_SETFL, 0);
	memset(got, 0, Big);
	check("recv, sent before close", recvall(s, got, Big) == Big && memcmp(big, got, Big) == 0);
	check("select, the end", ready(s, 0, 5000));
	check("recv, the end", recv(s, buf, sizeof buf, 0) == 0);
	close(s);

	/* a connect that does not wait */
	c = socket(AF_INET, SOCK_STREAM, 0);
	nonblock(c);
	check("connect, later", connect(c, ai->ai_addr, ai->ai_addrlen) < 0 && errno == EINPROGRESS);
	check("select, connected", ready(c, 1, 5000));
	check("connect again", connect(c, ai->ai_addr, ai->ai_addrlen) < 0 && errno == EISCONN);
	check("select, second call", ready(srv, 0, 5000));
	s = accept(srv, 0, 0);
	check("accept, second", s >= 0);
	shutdown(c, SHUT_RDWR);
	check("shutdown", recvall(s, buf, 1) == 0);
	close(c);
	close(s);

	/* nobody listens */
	((struct sockaddr_in*)ai->ai_addr)->sin_port = htons(Port+1);
	c = socket(AF_INET, SOCK_STREAM, 0);
	check("connect refused", connect(c, ai->ai_addr, ai->ai_addrlen) < 0);
	close(c);
	freeaddrinfo(ai);
	close(srv);
	free(big);
	free(got);
	printf("net: %s\n", failed ? "FAIL" : "PASS");
	exit(failed);
	return 0;
}
