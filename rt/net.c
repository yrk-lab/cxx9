/*
 * BSD sockets (include/sys/socket.h and its like) over Plan 9's /net:
 * TCP only.  A socket's number is an fd open on /dev/null, so it is
 * small and unique; the conversation's own fds stay inside.  A process
 * per connected socket reads into a buffer, one per listening socket
 * takes calls, and one dials when a connect must not block, so select
 * only looks at those.  Sockets whose processes still run are freed by
 * the last one.
 *
 * It uses libc and libip, and besides them only __errno and
 * __cxx_netproc (netproc.c).
 */
#include <u.h>
#include <libc.h>
#include <ip.h>

enum
{
	Nsock		= 64,		/* include/sys/select.h's FD_SETSIZE */
	Ncall		= 8,		/* calls waiting for accept */
	Nread		= 8192,

	/* include/sys/socket.h, netdb.h, sys/ioctl.h */
	Afinet		= 2,
	Afinet6		= 10,
	Sockstream	= 1,
	Fgetfl		= 3,
	Fsetfl		= 4,
	Ononblock	= 04000,
	Eaifail		= -4,
	Fionread	= 0x541B,
	Fionbio		= 0x5421,

	/* include/errno.h */
	Eio		= 5,
	Ebadf		= 9,
	Eagain		= 11,
	Enomem		= 12,
	Einval		= 22,
	Epipe		= 32,
	Eafnosupport	= 97,
	Econnreset	= 104,
	Eisconn		= 106,
	Einprogress	= 115,
};

/*
 * include/sys/socket.h, netinet/in.h, netdb.h.  The addresses are
 * structures within structures there, which places them, so here too.
 */
typedef struct Inaddr Inaddr;
struct Inaddr
{
	u32int	a;		/* network order, as the ports are */
};

typedef struct Inaddr6 Inaddr6;
struct Inaddr6
{
	uchar	a[16];
};

typedef struct Sockaddr Sockaddr;
struct Sockaddr
{
	u16int	family;
	char	data[14];
};

typedef struct Sockaddr4 Sockaddr4;
struct Sockaddr4
{
	u16int	family;
	uchar	port[2];
	Inaddr	addr;
	char	zero[8];
};

typedef struct Sockaddr6 Sockaddr6;
struct Sockaddr6
{
	u16int	family;
	uchar	port[2];
	u32int	flowinfo;
	Inaddr6	addr;
	u32int	scopeid;
};

typedef struct Addrinfo Addrinfo;
struct Addrinfo
{
	int	flags;
	int	family;
	int	socktype;
	int	protocol;
	uint	addrlen;
	Sockaddr	*addr;
	char	*canonname;
	Addrinfo	*next;
};

typedef struct Sock Sock;
struct Sock
{
	Lock	lk;
	int ref;	/* the socket and each running process */
	int closed;
	int family;
	int nonblock;
	int port;	/* bound */
	char addr[64];	/* dial string */

	int dialing;
	int dialed;	/* connect done; data >= 0 when it worked */

	int ctl;	/* conversation */
	int data;
	char dir[NETPATHLEN];
	uchar *buf;	/* read, not taken yet */
	int nbuf;
	int abuf;
	int eof;

	int listening;
	int calls[Ncall][2];	/* ctl, data */
	int ncall;
};

extern int	*__errno(void);
extern int	__cxx_netproc(void (*)(void*), void*);

const uchar	in6addr_any[16];
static Sock *socks[Nsock];
static Lock tablock;
static int fmtdone;

static Sock*
getsock(int fd)
{
	Sock *s;

	if(fd < 0 || fd >= Nsock)
		return nil;
	lock(&tablock);
	s = socks[fd];
	unlock(&tablock);
	return s;
}

static int
seterrno(int e)
{
	*__errno() = e;
	return -1;
}

static void
sockput(Sock *s)
{
	int i;

	lock(&s->lk);
	if(--s->ref > 0){
		unlock(&s->lk);
		return;
	}
	unlock(&s->lk);
	if(s->data >= 0)
		close(s->data);
	if(s->ctl >= 0)
		close(s->ctl);
	for(i = 0; i < s->ncall; i++){
		close(s->calls[i][0]);
		close(s->calls[i][1]);
	}
	free(s->buf);
	free(s);
}

int
socket(int d, int t, int)
{
	Sock *s;
	int fd;

	if(!fmtdone){
		fmtinstall('I', eipfmt);
		fmtdone = 1;
	}
	if(d != Afinet || t != Sockstream)	/* tcp!*!port takes IPv6 too */
		return seterrno(Eafnosupport);
	if((fd = open("/dev/null", OREAD)) < 0)
		return seterrno(Eio);
	if(fd >= Nsock){
		close(fd);
		return seterrno(Enomem);
	}
	s = mallocz(sizeof *s, 1);
	if(s == nil){
		close(fd);
		return seterrno(Enomem);
	}
	s->ref = 1;
	s->family = d;
	s->ctl = -1;
	s->data = -1;
	lock(&tablock);
	socks[fd] = s;
	unlock(&tablock);
	return fd;
}

/*
 * end the conversation, which ends the reader's read.  close delivers
 * what was sent; hangup, for a kernel without it, may not, and between
 * two programs on one 9front machine the other end doesn't hear of it
 */
static void
disconnect(Sock *s)
{
	if(fprint(s->ctl, "close") < 0)
		fprint(s->ctl, "hangup");
}

int
closesocket(int fd)
{
	Sock *s;
	char port[16];

	if((s = getsock(fd)) == nil)
		return close(fd);
	lock(&tablock);
	socks[fd] = nil;
	unlock(&tablock);
	lock(&s->lk);
	s->closed = 1;
	unlock(&s->lk);
	if(s->ctl >= 0 && !s->listening)
		disconnect(s);
	if(s->listening){	/* a call wakes the listener */
		snprint(port, sizeof port, "%d", s->port);
		close(dial(netmkaddr("127.0.0.1", "tcp", port), 0, 0, 0));
	}
	sockput(s);
	return close(fd);
}

/* an address to "tcp!addr!port" */
static int
dialstr(const Sockaddr *a, char *buf, int n)
{
	Sockaddr4 *a4;
	Sockaddr6 *a6;
	uchar ip[IPaddrlen];

	switch(a->family){
	case Afinet:
		a4 = (Sockaddr4*)a;
		v4tov6(ip, (uchar*)&a4->addr.a);
		snprint(buf, n, "tcp!%I!%d", ip, nhgets(a4->port));
		return 0;
	case Afinet6:
		a6 = (Sockaddr6*)a;
		snprint(buf, n, "tcp!%I!%d", a6->addr.a, nhgets(a6->port));
		return 0;
	}
	return -1;
}

/* "addr!port" to an address of at most n bytes; its length */
static uint
sockaddr(char *s, Sockaddr *a, uint n)
{
	Sockaddr4 *a4;
	Sockaddr6 *a6;
	uchar ip[IPaddrlen];
	char *p;
	int port;

	port = 0;
	if((p = strchr(s, '!')) != nil){
		*p = 0;
		port = atoi(p+1);
	}
	if(parseip(ip, s) == -1)
		memset(ip, 0, sizeof ip);
	if(p != nil)
		*p = '!';
	if(isv4(ip) && n >= sizeof *a4){
		a4 = (Sockaddr4*)a;
		memset(a4, 0, sizeof *a4);
		a4->family = Afinet;
		hnputs(a4->port, port);
		memmove(&a4->addr.a, ip+IPv4off, 4);
		return sizeof *a4;
	}
	if(n >= sizeof *a6){
		a6 = (Sockaddr6*)a;
		memset(a6, 0, sizeof *a6);
		a6->family = Afinet6;
		hnputs(a6->port, port);
		memmove(a6->addr.a, ip, IPaddrlen);
		return sizeof *a6;
	}
	return 0;
}

static void
reader(void *v)
{
	Sock *s;
	uchar *b;
	int n;

	s = v;
	b = malloc(Nread);
	for(;;){
		n = b == nil ? -1 : read(s->data, b, Nread);
		lock(&s->lk);
		if(n <= 0 || s->closed){
			s->eof = 1;
			unlock(&s->lk);
			break;
		}
		if(s->nbuf + n > s->abuf){
			s->abuf = s->nbuf + n + Nread;
			s->buf = realloc(s->buf, s->abuf);
			if(s->buf == nil){
				s->eof = 1;
				unlock(&s->lk);
				break;
			}
		}
		memmove(s->buf + s->nbuf, b, n);
		s->nbuf += n;
		unlock(&s->lk);
	}
	free(b);
	sockput(s);
}

/* s has a connection: start reading it */
static void
connected(Sock *s, int ctl, int data)
{
	lock(&s->lk);
	s->ctl = ctl;
	s->data = data;
	s->ref++;
	unlock(&s->lk);
	if(__cxx_netproc(reader, s) < 0){
		lock(&s->lk);
		s->eof = 1;
		s->ref--;
		unlock(&s->lk);
	}
}

static void
dialer(void *v)
{
	Sock *s;
	int ctl, data;

	s = v;
	ctl = -1;
	data = dial(s->addr, 0, s->dir, &ctl);
	if(data >= 0 && s->closed){
		close(data);
		close(ctl);
	}else if(data >= 0)
		connected(s, ctl, data);
	lock(&s->lk);
	s->dialing = 0;
	s->dialed = 1;
	unlock(&s->lk);
	sockput(s);
}

int
connect(int fd, const Sockaddr *a, uint)
{
	Sock *s;
	int ctl, data;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	if(s->dialed)	/* a second call after select: the outcome */
		return s->data >= 0 ? seterrno(Eisconn) : seterrno(Econnreset);
	if(s->dialing)
		return seterrno(Einprogress);
	if(dialstr(a, s->addr, sizeof s->addr) < 0)
		return seterrno(Eafnosupport);
	if(s->nonblock){
		lock(&s->lk);
		s->dialing = 1;
		s->ref++;
		unlock(&s->lk);
		if(__cxx_netproc(dialer, s) < 0){
			s->dialing = 0;
			sockput(s);
			return seterrno(Enomem);
		}
		return seterrno(Einprogress);
	}
	ctl = -1;
	if((data = dial(s->addr, 0, s->dir, &ctl)) < 0)
		return seterrno(Econnreset);
	s->dialed = 1;
	connected(s, ctl, data);
	return 0;
}

int
__cxx_bind(int fd, const Sockaddr *a, uint)
{
	Sock *s;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	if(a->family != Afinet)
		return seterrno(Eafnosupport);
	s->port = nhgets((uchar*)((const Sockaddr4*)a)->port);
	return 0;
}

static void
listener(void *v)
{
	Sock *s;
	char ldir[NETPATHLEN];
	int lctl, data;

	s = v;
	for(;;){
		lctl = listen(s->dir, ldir);
		if(lctl < 0 || s->closed){
			if(lctl >= 0)
				close(lctl);
			break;
		}
		data = accept(lctl, ldir);
		if(data < 0){
			close(lctl);
			continue;
		}
		lock(&s->lk);
		if(s->ncall == Ncall || s->closed){
			unlock(&s->lk);
			close(data);
			close(lctl);
			continue;
		}
		s->calls[s->ncall][0] = lctl;
		s->calls[s->ncall][1] = data;
		s->ncall++;
		unlock(&s->lk);
	}
	sockput(s);
}

int
__cxx_listen(int fd, int)
{
	Sock *s;
	char port[16];

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	snprint(port, sizeof port, "%d", s->port);
	if((s->ctl = announce(netmkaddr("*", "tcp", port), s->dir)) < 0)
		return seterrno(Eio);
	lock(&s->lk);
	s->listening = 1;
	s->ref++;
	unlock(&s->lk);
	if(__cxx_netproc(listener, s) < 0){
		s->listening = 0;
		sockput(s);
		return seterrno(Enomem);
	}
	return 0;
}

int
__cxx_accept(int fd, Sockaddr *a, uint *n)
{
	Sock *s, *c;
	NetConnInfo *ni;
	int cfd, ctl, data;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	for(;;){
		lock(&s->lk);
		if(s->ncall > 0)
			break;
		unlock(&s->lk);
		if(s->nonblock)
			return seterrno(Eagain);
		sleep(5);
	}
	ctl = s->calls[0][0];
	data = s->calls[0][1];
	s->ncall--;
	memmove(s->calls[0], s->calls[1], s->ncall * sizeof s->calls[0]);
	unlock(&s->lk);
	if((cfd = socket(Afinet, Sockstream, 0)) < 0){
		close(data);
		close(ctl);
		return -1;
	}
	c = getsock(cfd);
	c->dialed = 1;
	ni = getnetconninfo(nil, data);
	if(a != nil && n != nil){
		if(ni != nil && ni->rsys != nil && ni->rserv != nil){
			snprint(c->addr, sizeof c->addr, "%s!%s", ni->rsys, ni->rserv);
			*n = sockaddr(c->addr, a, *n);
		}else
			*n = 0;
	}
	freenetconninfo(ni);
	connected(c, ctl, data);
	return cfd;
}

long
__cxx_send(int fd, const void *b, long n, int)
{
	Sock *s;
	long r;

	if((s = getsock(fd)) == nil || s->data < 0)
		return seterrno(Ebadf);
	if((r = write(s->data, b, n)) < 0)
		return seterrno(Epipe);
	return r;
}

long
__cxx_recv(int fd, void *b, long n, int)
{
	Sock *s;

	if((s = getsock(fd)) == nil || s->data < 0)
		return seterrno(Ebadf);
	for(;;){
		lock(&s->lk);
		if(s->nbuf > 0 || s->eof)
			break;
		unlock(&s->lk);
		if(s->nonblock)
			return seterrno(Eagain);
		sleep(5);
	}
	if(n > s->nbuf)
		n = s->nbuf;
	memmove(b, s->buf, n);
	s->nbuf -= n;
	memmove(s->buf, s->buf + n, s->nbuf);
	unlock(&s->lk);
	return n;
}

static int
readable(Sock *s)
{
	int r;

	lock(&s->lk);
	r = s->listening ? s->ncall > 0 : s->nbuf > 0 || s->eof;
	unlock(&s->lk);
	return r;
}

static int
writable(Sock *s)
{
	return s->dialed;
}

/* the sets are of 64 bits; us is the longest to wait, -1 for no limit */
int
__cxx_select(int nfd, uvlong *r, uvlong *w, uvlong *e, vlong us)
{
	uvlong ro, wo, bit;
	Sock *s;
	vlong end;
	int fd, k;

	end = nsec() + us*1000;
	for(;;){
		ro = 0;
		wo = 0;
		k = 0;
		for(fd = 0; fd < nfd && fd < Nsock; fd++){
			if((s = getsock(fd)) == nil)
				continue;
			bit = 1ULL<<fd;
			if(r != nil && (*r & bit) != 0 && readable(s)){
				ro |= bit;
				k++;
			}
			if(w != nil && (*w & bit) != 0 && writable(s)){
				wo |= bit;
				k++;
			}
		}
		if(k > 0 || (us >= 0 && nsec() >= end))
			break;
		sleep(5);
	}
	if(r != nil)
		*r = ro;
	if(w != nil)
		*w = wo;
	if(e != nil)
		*e = 0;
	return k;
}

int
ioctl(int fd, ulong req, ...)
{
	Sock *s;
	va_list arg;
	int *p;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	va_start(arg, req);
	p = va_arg(arg, int*);
	va_end(arg);
	switch(req){
	case Fionread:
		lock(&s->lk);
		*p = s->nbuf;
		unlock(&s->lk);
		return 0;
	case Fionbio:
		s->nonblock = *p != 0;
		return 0;
	}
	return seterrno(Einval);
}

int
fcntl(int fd, int cmd, ...)
{
	Sock *s;
	va_list arg;
	int v;

	if((s = getsock(fd)) == nil)
		return seterrno(Einval);
	switch(cmd){
	case Fgetfl:
		return s->nonblock ? Ononblock : 0;
	case Fsetfl:
		va_start(arg, cmd);
		v = va_arg(arg, int);
		va_end(arg);
		s->nonblock = (v & Ononblock) != 0;
		return 0;
	}
	return seterrno(Einval);
}

int
setsockopt(int, int, int, const void*, uint)
{
	return 0;
}

int
shutdown(int fd, int)
{
	Sock *s;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	if(s->ctl >= 0 && !s->listening)
		disconnect(s);
	return 0;
}

/* names through cs: "tcp!host!port" gives "/net/tcp/clone addr!port" lines */
int
getaddrinfo(const char *h, const char *serv, const Addrinfo*, Addrinfo **res)
{
	Addrinfo *ai, **l;
	char q[256], line[256], *p;
	int fd, n;

	*res = nil;
	snprint(q, sizeof q, "tcp!%s!%s", h != nil ? h : "127.0.0.1", serv != nil ? serv : "0");
	if((fd = open("/net/cs", ORDWR)) < 0)
		return Eaifail;
	if(write(fd, q, strlen(q)) < 0){
		close(fd);
		return Eaifail;
	}
	seek(fd, 0, 0);
	l = res;
	while((n = read(fd, line, sizeof line - 1)) > 0){
		line[n] = 0;
		if((p = strchr(line, ' ')) == nil)
			continue;
		ai = mallocz(sizeof *ai + sizeof(Sockaddr6), 1);
		if(ai == nil)
			break;
		ai->addr = (Sockaddr*)(ai+1);
		ai->addrlen = sockaddr(p+1, ai->addr, sizeof(Sockaddr6));
		ai->family = ai->addr->family;
		ai->socktype = Sockstream;
		*l = ai;
		l = &ai->next;
	}
	close(fd);
	return *res != nil ? 0 : Eaifail;
}

void
freeaddrinfo(Addrinfo *a)
{
	Addrinfo *n;

	for(; a != nil; a = n){
		n = a->next;
		free(a);
	}
}

const char*
gai_strerror(int)
{
	return "cannot translate the address (cs)";
}

u32int
htonl(u32int v)
{
	uchar b[4];

	hnputl(b, v);
	return *(u32int*)b;
}

u16int
htons(u16int v)
{
	uchar b[2];

	hnputs(b, v);
	return *(u16int*)b;
}

u32int
ntohl(u32int v)
{
	return htonl(v);
}

u16int
ntohs(u16int v)
{
	return htons(v);
}
