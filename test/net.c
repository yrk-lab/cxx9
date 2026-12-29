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
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

enum
{
	Port	= 17099,
	From	= 17101,	/* connect's own */
	Big	= 1200000,	/* more than a connection holds */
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
server(ulong addr)
{
	struct sockaddr_in a;
	int fd;

	fd = socket(AF_INET, SOCK_STREAM, 0);
	memset(&a, 0, sizeof a);
	a.sin_family = AF_INET;
	a.sin_port = htons(Port);
	a.sin_addr.s_addr = htonl(addr);
	if(fd < 0 || bind(fd, (struct sockaddr*)&a, sizeof a) < 0 || listen(fd, 5) < 0)
		return -1;
	nonblock(fd);
	return fd;
}

extern int	__cxx_netbatch;

/* two UDP sockets, one bound to a port and one to whatever sendto takes */
static void
udp(void)
{
	struct sockaddr_in a, from;
	struct sockaddr_storage any;
	socklen_t n;
	char buf[100], host[NI_MAXHOST], serv[NI_MAXSERV];
	int s, c, i, k;

	s = socket(AF_INET, SOCK_DGRAM, 0);
	memset(&a, 0, sizeof a);
	a.sin_family = AF_INET;
	a.sin_port = htons(Port);
	check("udp, bind", s >= 0 && bind(s, (struct sockaddr*)&a, sizeof a) == 0);
	nonblock(s);
	n = sizeof from;
	check("udp, nothing", recvfrom(s, buf, sizeof buf, 0, (struct sockaddr*)&from, &n) < 0 && errno == EAGAIN);
	c = socket(AF_INET, SOCK_DGRAM, 0);
	check("inet_pton", inet_pton(AF_INET, "127.0.0.1", &a.sin_addr) == 1 && a.sin_addr.s_addr == htonl(INADDR_LOOPBACK)
		&& inet_pton(AF_INET, "127.0.0", &a.sin_addr) == 0 && inet_pton(AF_INET, "::1", &a.sin_addr) == 0);
	inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
	check("sendto", sendto(c, "one", 3, 0, (struct sockaddr*)&a, sizeof a) == 3
		&& sendto(c, "three", 5, 0, (struct sockaddr*)&a, sizeof a) == 5);
	check("udp, select", ready(s, 0, 5000) && ready(s, 1, 0));
	n = sizeof from;
	check("recvfrom", recvfrom(s, buf, sizeof buf, 0, (struct sockaddr*)&from, &n) == 3
		&& memcmp(buf, "one", 3) == 0 && n == sizeof from && from.sin_addr.s_addr == a.sin_addr.s_addr);
	n = sizeof any;
	check("getsockname", getsockname(c, (struct sockaddr*)&any, &n) == 0
		&& ((struct sockaddr_in*)&any)->sin_port == from.sin_port && from.sin_port != 0);
	check("getnameinfo", getnameinfo((struct sockaddr*)&from, sizeof from, host, sizeof host, serv, sizeof serv,
		NI_NUMERICHOST|NI_NUMERICSERV) == 0 && strcmp(host, "127.0.0.1") == 0 && atoi(serv) == ntohs(from.sin_port));
	check("udp, cut short", ready(s, 0, 5000) && recvfrom(s, buf, 2, 0, 0, 0) == 2 && !ready(s, 0, 50));
	check("udp, answer", sendto(s, "back", 4, 0, (struct sockaddr*)&from, sizeof from) == 4
		&& recvfrom(c, buf, sizeof buf, 0, 0, 0) == 4 && memcmp(buf, "back", 4) == 0);

	/* the port is free again, so the process that read it has gone */
	close(s);
	k = -1;
	for(i = 0; i < 100 && k < 0; i++){
		ready(c, 0, 20);
		s = socket(AF_INET, SOCK_DGRAM, 0);
		k = bind(s, (struct sockaddr*)&a, sizeof a);
		close(s);
	}
	check("udp, bind again", k == 0);
	close(c);
}

/* sends held back until the program waits */
static void
batch(int c, int s)
{
	int q;

	__cxx_netbatch = 1;
	send(c, "ab", 2, 0);
	send(c, "cd", 2, 0);
	usleep(300*1000);
	q = -1;
	ioctl(s, FIONREAD, &q);
	check("batch, held", q == 0);
	check("batch, sent", ready(s, 0, 5000) && ioctl(s, FIONREAD, &q) == 0 && q == 4);
	__cxx_netbatch = 0;
}

/*
 * Sends to one that doesn't read: nobody reads a call before it is
 * accepted.  A send that must not block takes what there is room for,
 * select tells when there is more, and nothing is lost or out of order.
 */
static void
slow(int srv, struct addrinfo *ai, char *big, char *got)
{
	static char *what[] = {"slow", "slow, few bytes", "slow, batch"};
	int c, s, i, m, n, r;

	for(i = 0; i < 3; i++){
		m = i == 1 ? 10 : 1000;
		__cxx_netbatch = i == 2;
		c = socket(AF_INET, SOCK_STREAM, 0);
		check(what[i], connect(c, ai->ai_addr, ai->ai_addrlen) == 0);
		nonblock(c);
		check("select, room", ready(c, 1, 0));
		r = 0;
		for(n = 0; n < Big; n += r){
			r = Big-n < m ? Big-n : m;
			if((r = send(c, big+n, r, 0)) < 0){
				if(errno != EAGAIN)
					break;
				/* some are still on their way to the other end */
				if(!ready(c, 1, 1000))
					break;
				r = 0;
			}
		}
		check("send, full", r < 0 && errno == EAGAIN && n > 0 && n < Big);
		check("select, full", !ready(c, 1, 50));
		check("select, a slow call", ready(srv, 0, 5000));
		s = accept(srv, 0, 0);
		ready(s, 0, 0);
		check("select, room again", ready(c, 1, 5000));
		fcntl(s, F_SETFL, 0);
		if(i == 2)	/* close sends what is held */
			n += send(c, big+n, 100, 0);
		close(c);
		memset(got, 0, Big);
		check("recv, slow", recvall(s, got, Big) == n && memcmp(big, got, n) == 0);
		close(s);
	}
	__cxx_netbatch = 0;
}

/* a closed socket's port is free at once, also if nothing can call it */
static void
reuse(void)
{
	struct sockaddr_in a;
	int i, j, s, ok;
	time_t t;

	t = time(0);
	ok = 1;
	for(i = 0; i < 10 && ok; i++){
		for(j = 0; j < 100 && (s = server(INADDR_ANY)) < 0; j++)
			sleep(10);
		ok = s >= 0 && close(s) == 0;
	}
	check("listen again", ok && time(0) - t < 5);
	memset(&a, 0, sizeof a);
	a.sin_family = AF_INET;
	a.sin_port = htons(Port);
	t = time(0);
	for(i = 0; i < 10 && ok; i++){
		s = socket(AF_INET, SOCK_DGRAM, 0);
		for(j = 0; j < 100 && bind(s, (struct sockaddr*)&a, sizeof a) < 0; j++)
			sleep(10);
		ok = j < 100;
		close(s);
	}
	check("udp, bind again", ok && time(0) - t < 5);
}

/* listens at one address, and connects from one port */
static void
bound(void)
{
	struct ifaddrs *all, *f;
	struct sockaddr_in a, from;
	socklen_t n;
	int srv, c, s;

	srv = server(INADDR_LOOPBACK);
	check("listen, one address", srv >= 0);
	n = sizeof a;
	check("getsockname", getsockname(srv, (struct sockaddr*)&a, &n) == 0
		&& a.sin_addr.s_addr == htonl(INADDR_LOOPBACK) && a.sin_port == htons(Port));
	c = socket(AF_INET, SOCK_STREAM, 0);
	memset(&from, 0, sizeof from);
	from.sin_family = AF_INET;
	from.sin_port = htons(From);
	check("bind, connect", bind(c, (struct sockaddr*)&from, sizeof from) == 0
		&& connect(c, (struct sockaddr*)&a, sizeof a) == 0);
	check("select, bound call", ready(srv, 0, 5000));
	n = sizeof from;
	s = accept(srv, (struct sockaddr*)&from, &n);
	check("its port", s >= 0 && from.sin_port == htons(From));
	close(c);
	close(s);
	getifaddrs(&all);
	for(f = all; f != 0; f = f->ifa_next)
		if(f->ifa_addr->sa_family == AF_INET && (f->ifa_flags & IFF_LOOPBACK) == 0)
			break;
	if(f != 0){
		a.sin_addr = ((struct sockaddr_in*)f->ifa_addr)->sin_addr;
		c = socket(AF_INET, SOCK_STREAM, 0);
		check("another address refused", connect(c, (struct sockaddr*)&a, sizeof a) < 0);
		close(c);
	}
	freeifaddrs(all);
	check("close, one address", close(srv) == 0);
}

/* the VM's own address and the loopback */
static void
ifaddrs(void)
{
	struct ifaddrs *all, *f;
	int lo, broad;

	lo = broad = 0;
	check("getifaddrs", getifaddrs(&all) == 0);
	for(f = all; f != 0; f = f->ifa_next){
		if(f->ifa_addr->sa_family != AF_INET)
			continue;
		if(f->ifa_flags & IFF_LOOPBACK)
			lo++;
		if(f->ifa_flags & IFF_BROADCAST && f->ifa_broadaddr->sa_family == AF_INET
		&& (((struct sockaddr_in*)f->ifa_broadaddr)->sin_addr.s_addr
			| ((struct sockaddr_in*)f->ifa_netmask)->sin_addr.s_addr) == 0xffffffff)
			broad++;
	}
	freeifaddrs(all);
	check("loopback's address", lo == 1);
	check("a broadcast address", broad >= 1);
}

int
main(void)
{
	struct sockaddr_storage from;
	struct addrinfo *ai;
	socklen_t n;
	char buf[100], *big, *got;
	int srv, c, s, i, q;
	fd_set all;

	FD_ZERO(&all);
	FD_SET(FD_SETSIZE-1, &all);
	check("fd_set", FD_ISSET(FD_SETSIZE-1, &all) && !FD_ISSET(FD_SETSIZE-65, &all));
	reuse();
	udp();
	ifaddrs();

	check("AF_INET6 refused", socket(AF_INET6, SOCK_STREAM, 0) < 0 && errno == EAFNOSUPPORT);
	srv = server(INADDR_ANY);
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

	batch(c, s);
	recv(s, buf, 4, 0);
	n = sizeof from;
	check("getpeername", getpeername(c, (struct sockaddr*)&from, &n) == 0
		&& ((struct sockaddr_in*)&from)->sin_port == htons(Port));

	/* more than one read's worth */
	big = malloc(Big);
	got = malloc(Big);
	for(i = 0; i < Big; i++)
		big[i] = i*7 + i/251;
	fcntl(s, F_SETFL, 0);
	ready(c, 0, 0);	/* from now on it is read, or the send would wait for ever */
	check("send, big", send(s, big, Big, 0) == Big);
	check("recv, big", recvall(c, got, Big) == Big && memcmp(big, got, Big) == 0);

	/* the end, after what was sent just before it */
	ready(s, 0, 0);
	send(c, big, Big, 0);
	check("close", close(c) == 0);
	fcntl(s, F_SETFL, 0);
	memset(got, 0, Big);
	check("recv, sent before close", recvall(s, got, Big) == Big && memcmp(big, got, Big) == 0);
	check("select, the end", ready(s, 0, 5000));
	check("recv, the end", recv(s, buf, sizeof buf, 0) == 0);
	close(s);

	slow(srv, ai, big, got);

	/* a connect that does not wait */
	c = socket(AF_INET, SOCK_STREAM, 0);
	nonblock(c);
	check("connect, later", connect(c, ai->ai_addr, ai->ai_addrlen) < 0 && errno == EINPROGRESS);
	check("select, connected", ready(c, 1, 5000));
	n = sizeof q;
	check("SO_ERROR, none", getsockopt(c, SOL_SOCKET, SO_ERROR, &q, &n) == 0 && q == 0);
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
	c = socket(AF_INET, SOCK_STREAM, 0);
	nonblock(c);
	connect(c, ai->ai_addr, ai->ai_addrlen);
	n = sizeof q;
	check("SO_ERROR, refused", ready(c, 1, 5000)
		&& getsockopt(c, SOL_SOCKET, SO_ERROR, &q, &n) == 0 && q == ECONNREFUSED);
	close(c);
	freeaddrinfo(ai);
	close(srv);
	bound();
	free(big);
	free(got);
	printf("net: %s\n", failed ? "FAIL" : "PASS");
	exit(failed);
	return 0;
}
