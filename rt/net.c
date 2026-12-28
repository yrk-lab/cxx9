/*
 * BSD sockets (include/sys/socket.h and its like) over Plan 9's /net:
 * TCP and UDP; and Unix socket pairs over pipes (socketpair).  A socket's number is an fd open on /dev/null, so it is
 * small and unique; the conversation's own fds stay inside.  A process
 * per connected socket reads into a buffer, one per listening socket
 * takes calls, one per UDP socket takes datagrams, and one dials when a
 * connect must not block, so select only looks at those.  A connected
 * socket's reader starts when the program first receives or selects
 * to, and a push (of tls) stops it with a note, "cxx9: stop reading".  Sockets whose
 * processes still run are freed by the last one.
 *
 * A send is a write, so two sends can arrive apart.  A program that
 * would have what it sends between two waits arrive together, in one
 * write, sets __cxx_netbatch: then a send waits in the socket's buffer
 * until that is full, or the program selects, receives, accepts, closes
 * or calls __cxx_netflush, as it must before it sleeps (rt/time.c's
 * __cxx_presleep).
 *
 * A socket pair is a pipe, whose writes keep their bounds: each
 * sendmsg is one write, a message, and the reader keeps them apart.
 * The fds a message passes (SCM_RIGHTS) go through /srv, posted by the
 * sender and removed by the receiver, but for shared memory's
 * (rt/shm.c), which go as the offset of their block.
 *
 * A write to a connection waits when the kernel's queue of what the other
 * end hasn't acknowledged is full.  So that a socket that must not block
 * doesn't, send looks at the queue's length, in the conversation's
 * status, and keeps it short enough; and select says whether a send would
 * be taken.  Between two programs on one 9front machine what is written
 * goes to the other end's queue of what it hasn't read, so that one's
 * length counts too.
 *
 * It uses libc and libip, and besides them only __errno,
 * __cxx_netproc (netproc.c) and shm.c.
 */
#include <u.h>
#include <libc.h>
#include <ip.h>

enum
{
	Nsock		= 1024,		/* include/sys/select.h's FD_SETSIZE */
	Ncall		= 8,		/* calls waiting for accept */
	Nread		= 8192,
	Nout		= 16*1024,	/* sends held */
	Nqueue		= 64*1024-1,	/* the least limit of a kernel's queue */
	Nlocal		= 256*1024,	/* the limit within a machine: a pipe's */
	Nover		= 256,		/* what it counts for a write, besides the bytes */
	Ndgram		= 64,		/* datagrams waiting for recvfrom */
	Mtu		= 2048,		/* the longest kept */

	/* include/sys/socket.h, netdb.h, sys/ioctl.h */
	Afunspec	= 0,
	Afunix		= 1,
	Afinet		= 2,
	Afinet6		= 10,
	Sockstream	= 1,
	Fgetfd		= 1,
	Fsetfd		= 2,
	Sockdgram	= 2,
	Sockseqpacket	= 5,
	Socktype	= 0xf,		/* the rest are flags */
	Socknonblock	= 04000,
	Scmrights	= 1,
	Msgctrunc	= 0x8,
	Msgtrunc	= 0x20,
	Msgdontwait	= 0x40,
	Fdupfd		= 0,
	Fdupfdcloexec	= 1030,
	Nmsg		= 32*1024,	/* a pipe's longest whole write */
	Nsrvname	= 31,
	Protocoltcp	= 6,
	Protocoludp	= 17,
	Solsocket	= 1,
	Soerror		= 4,
	Fgetfl		= 3,
	Fsetfl		= 4,
	Fgetlk		= 5,
	Fsetlk		= 6,
	Fsetlkw		= 7,
	Ononblock	= 04000,
	Aipassive	= 1,
	Ainumerichost	= 4,
	Eainoname	= -2,
	Eaifail		= -4,
	Eaifamily	= -6,
	Eaimemory	= -10,
	Fionread	= 0x541B,
	Fionbio		= 0x5421,

	/* include/net/if.h */
	Iffup		= 1,
	Iffbroadcast	= 2,
	Iffloopback	= 8,

	/* include/errno.h */
	Eio		= 5,
	Ebadf		= 9,
	Eagain		= 11,
	Enomem		= 12,
	Emfile		= 24,
	Ebusy		= 16,
	Einval		= 22,
	Epipe		= 32,
	Emsgsize	= 90,
	Eafnosupport	= 97,
	Eaddrinuse	= 98,
	Econnreset	= 104,
	Eisconn		= 106,
	Enotconn	= 107,
	Econnrefused	= 111,
	Einprogress	= 115,
};

/* include/sys/socket.h, netinet/in.h, netdb.h */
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
	uchar	addr[4];
	char	zero[8];
};

typedef struct Sockaddr6 Sockaddr6;
#pragma pack on
struct Sockaddr6
{
	u16int	family;
	uchar	port[2];
	u32int	flowinfo;
	uchar	addr[16];
	u32int	scopeid;
};
#pragma pack off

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

/* include/ifaddrs.h's, and what its pointers point to */
typedef struct Ifaddrs Ifaddrs;
struct Ifaddrs
{
	Ifaddrs	*next;
	char	*name;
	uint	flags;
	Sockaddr	*addr;
	Sockaddr	*mask;
	Sockaddr	*broad;
	void	*data;
	union {
		Sockaddr	a;
		Sockaddr6	a6;
	} a[3];
	char	dev[64];
};

/* include/sys/socket.h, sys/uio.h */
typedef struct Iovec Iovec;
struct Iovec
{
	void	*base;
	usize	len;
};

typedef struct Msghdr Msghdr;
struct Msghdr
{
	void	*name;
	uint	namelen;
	Iovec	*iov;
	usize	iovlen;
	void	*control;
	usize	controllen;
	int	flags;
};

typedef struct Cmsghdr Cmsghdr;
struct Cmsghdr
{
	usize	len;
	int	level;
	int	type;
};

/* an fd in a message: 's', shared memory; 'u', a socket pair's end; 'f' */
typedef struct Rec Rec;
struct Rec
{
	char	kind;
	char	name[Nsrvname];	/* in /srv, or the block's offset */
};

typedef struct Dgram Dgram;
struct Dgram
{
	uchar	ip[IPaddrlen];
	uchar	port[2];
	int	n;
	uchar	data[Mtu];
};

typedef struct Sock Sock;
struct Sock
{
	Lock	lk;
	int ref;	/* the socket and each running process */
	int closed;
	int nfd;	/* fds naming it */
	int unix;	/* a pipe: messages, each after its length */
	int family;
	int type;
	int nonblock;
	uchar laddr[IPaddrlen];	/* bound; zero is any */
	int port;
	char addr[64];	/* dial string */

	int dialing;
	int dialed;	/* connect done; data >= 0 when it worked */

	int ctl;	/* conversation */
	int data;
	char dir[NETPATHLEN];
	int reading;	/* the reader runs */
	int readerpid;
	int pushing;
	int pushed;	/* 1 when the push worked, -1 when it failed */
	int (*push)(int, void*);
	void *pusharg;
	uchar *buf;	/* read, not taken yet */
	int nbuf;
	int abuf;
	int eof;

	int listening;
	int calls[Ncall][2];	/* ctl, data */
	int ncall;

	uchar *out;	/* sent, not yet written */
	int nout;
	int outerr;
	int room;	/* bytes the kernel's queue has room for, or more */
	int nwrite;	/* writes since it was seen empty */
	int local;	/* 1 if peer is the other end's directory, -1 if elsewhere */
	char peer[NETPATHLEN];

	Dgram *dgram;	/* [Ndgram], in a ring */
	int dgram0;
	int ndgram;
};

extern int	*__errno(void);
extern long	__cxx_recv(int, void*, long, int);
extern long	recvfrom(int, void*, long, int, Sockaddr*, uint*);
extern int	__cxx_netproc(void (*)(void*), void*);
extern int	__cxx_isshm(int);
extern int	__cxx_filelock(int, int, void*);	/* flock.c */
extern uvlong	__cxx_shmsend(int);
extern int	__cxx_shmrecv(uvlong);
extern int	__cxx_shmclose(int);
extern int	__cxx_shmdup(int, int);
extern int	shm_open(const char*, int, uint);
int	closesocket(int);
long	sendmsg(int, const Msghdr*, int);
long	recvmsg(int, Msghdr*, int);

const uchar	in6addr_any[16];
int	__cxx_netbatch;
int	(*__cxx_stdinready)(void);	/* rt/stdio.c's __cxx_stdinread would not wait */
static uchar	noaddr[4];
static int	udpbind(Sock*);
static Sock *socks[Nsock];
static Lock tablock;
static int fmtdone;

static Sock*
findsock(int fd)
{
	Sock *s;

	if(fd < 0 || fd >= Nsock)
		return nil;
	lock(&tablock);
	s = socks[fd];
	unlock(&tablock);
	return s;
}

/*
 * a socket pair's end: fd is the pipe's, so that a program started
 * with it has it, and the Sock reads and writes a dup of it
 */
static Sock*
pipesock(int fd)
{
	Sock *s;
	int d;

	if(fd < 0 || fd >= Nsock || (d = dup(fd, -1)) < 0)
		return nil;
	if((s = mallocz(sizeof *s, 1)) == nil){
		close(d);
		return nil;
	}
	s->ref = 1;
	s->nfd = 1;
	s->family = Afunix;
	s->type = Sockseqpacket;
	s->unix = 1;
	s->ctl = -1;
	s->data = d;
	s->dialed = 1;
	lock(&tablock);
	if(socks[fd] == nil){
		socks[fd] = s;
		unlock(&tablock);
		return s;
	}
	unlock(&tablock);	/* another thread was first */
	close(d);
	free(s);
	return findsock(fd);
}

/*
 * fd's socket.  A pipe is a socket pair's end that came from the
 * program that started this one, whose own Sock went with its exec.
 */
static Sock*
getsock(int fd)
{
	Sock *s;
	char path[32];

	if((s = findsock(fd)) != nil || fd < 0 || fd >= Nsock)
		return s;
	if(fd2path(fd, path, sizeof path) < 0 || strncmp(path, "#|/data", 7) != 0)
		return nil;
	return pipesock(fd);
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
	free(s->out);
	free(s->dgram);
	free(s->buf);
	free(s);
}

/* a socket's fd, and its Sock */
static int
newsock(int d, int t)
{
	Sock *s;
	int fd;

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
	s->nfd = 1;
	s->family = d;
	s->type = t & Socktype;
	s->nonblock = (t & Socknonblock) != 0;
	s->ctl = -1;
	s->data = -1;
	lock(&tablock);
	socks[fd] = s;
	unlock(&tablock);
	return fd;
}

int
socket(int d, int t, int)
{
	if(!fmtdone){
		fmtinstall('I', eipfmt);
		fmtdone = 1;
	}
	/* tcp!*!port takes IPv6 too */
	if(d != Afinet || (t & Socktype) != Sockstream && (t & Socktype) != Sockdgram)
		return seterrno(Eafnosupport);
	return newsock(d, t);
}

/* a pipe end as a connected socket pair's end */
static int
unixsock(int t, int fd)
{
	Sock *s;

	if((s = pipesock(fd)) == nil){
		close(fd);
		return seterrno(Emfile);
	}
	s->nonblock = (t & Socknonblock) != 0;
	return fd;
}

int
socketpair(int d, int t, int, int *sv)
{
	int p[2];

	if(d != Afunix || (t & Socktype) != Sockstream && (t & Socktype) != Sockseqpacket)
		return seterrno(Eafnosupport);
	if(pipe(p) < 0)
		return seterrno(Emfile);
	if((sv[0] = unixsock(t, p[0])) < 0){
		close(p[1]);
		return -1;
	}
	if((sv[1] = unixsock(t, p[1])) < 0){
		closesocket(sv[0]);
		return -1;
	}
	return 0;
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

/* finds the other end of a connection within the machine */
static void
findpeer(Sock *s)
{
	NetConnInfo *ni, *o;
	Dir *d;
	char dir[NETPATHLEN], *p;
	int fd, i, n;

	s->local = -1;
	if((ni = getnetconninfo(s->dir, -1)) == nil)
		return;
	if(strcmp(ni->lsys, ni->rsys) != 0){
		freenetconninfo(ni);
		return;
	}
	snprint(dir, sizeof dir, "%s", s->dir);
	if((p = strrchr(dir, '/')) != nil)
		*p = 0;
	d = nil;
	n = 0;
	if((fd = open(dir, OREAD)) >= 0){
		n = dirreadall(fd, &d);
		close(fd);
	}
	for(i = 0; i < n && s->local < 0; i++){
		if((d[i].mode & DMDIR) == 0)
			continue;
		snprint(s->peer, sizeof s->peer, "%s/%s", dir, d[i].name);
		if((o = getnetconninfo(s->peer, -1)) == nil)
			continue;
		if(strcmp(o->lserv, ni->rserv) == 0 && strcmp(o->rserv, ni->lserv) == 0
		&& strcmp(o->lsys, ni->rsys) == 0 && strcmp(o->rsys, ni->lsys) == 0)
			s->local = 1;
		freenetconninfo(o);
	}
	free(d);
	freenetconninfo(ni);
}

/*
 * The length of a conversation's qin or qout, 0 if nothing can be sent;
 * and the least limit of its queues, which grows with the window's scale,
 * on 9legacy up to 4 bits.
 */
static int
queued(char *dir, char *q, int *limit)
{
	char buf[512], *p;
	int fd, i, k, n;

	*limit = Nqueue;
	snprint(buf, sizeof buf, "%s/status", dir);
	if((fd = open(buf, OREAD)) < 0)
		return 0;
	n = read(fd, buf, sizeof buf - 1);
	close(fd);
	if(n <= 0)
		return 0;
	buf[n] = 0;
	if(strncmp(buf, "Established", 11) != 0 && strncmp(buf, "Close_wait", 10) != 0)
		return 0;
	k = 4;
	p = strstr(buf, " swin ");	/* " swin n>>scale rwin n>>scale" */
	for(i = 0; i < 2; i++){
		if(p == nil || (p = strstr(p, ">>")) == nil){
			k = 0;
			break;
		}
		p += 2;
		if(atoi(p) < k)
			k = atoi(p);
	}
	*limit = Nqueue<<k;
	if((p = strstr(buf, q)) == nil)
		return 0;
	return atoi(p + strlen(q));
}

/*
 * How many bytes a write takes without waiting.  The queue is looked at
 * only when the last known number, less what was written since, is under
 * want.  Nout are kept for close, which writes what s holds without
 * looking.  A write to a connection that has ended fails at once.
 */
static int
room(Sock *s, int want)
{
	int limit, m, n;

	if(s->room >= want)
		return s->room;
	if(s->local == 0)
		findpeer(s);
	n = queued(s->dir, " qout ", &limit);
	if(s->local > 0){
		n += queued(s->peer, " qin ", &m);
		if(limit > Nlocal)
			limit = Nlocal;
	}
	if(n == 0)
		s->nwrite = 0;
	s->room = limit - Nout - n - s->nwrite*Nover;
	if(s->room < 0)
		s->room = 0;
	return s->room;
}

static long
put(Sock *s, const void *b, long n)
{
	s->room = s->room > n+Nover ? s->room - n-Nover : 0;
	s->nwrite++;
	return write(s->data, b, n);
}

/* writes what s holds; without wait, only if there is room for it */
static void
flush(Sock *s, int wait)
{
	int n;

	if((n = s->nout) == 0 || !wait && !s->outerr && room(s, n) < n)
		return;
	s->nout = 0;
	if(!s->outerr && put(s, s->out, n) != n)
		s->outerr = 1;
}

/* writes what every socket holds, but doesn't wait for one that must not block */
void
__cxx_netflush(void)
{
	Sock *s;
	int fd;

	if(!__cxx_netbatch)
		return;
	for(fd = 0; fd < Nsock; fd++)
		if((s = socks[fd]) != nil && s->nout > 0)
			flush(s, !s->nonblock);
}

/* a datagram wakes a UDP socket's process, which sees that it is closed */
static void
wakedgram(Sock *s)
{
	NetConnInfo *ni;
	Udphdr h;

	if((ni = getnetconninfo(s->dir, -1)) == nil)
		return;
	memset(&h, 0, sizeof h);
	if(ipcmp(s->laddr, IPnoaddr) != 0)
		ipmove(h.raddr, s->laddr);
	else
		v4tov6(h.raddr, (uchar*)"\177\0\0\1");
	hnputs(h.rport, atoi(ni->lserv));
	freenetconninfo(ni);
	write(s->data, &h, Udphdrsize);
}

int
closesocket(int fd)
{
	Sock *s;
	char addr[64];

	if(__cxx_isshm(fd))
		return __cxx_shmclose(fd);
	if((s = findsock(fd)) == nil)
		return close(fd);
	lock(&tablock);
	socks[fd] = nil;
	unlock(&tablock);
	lock(&s->lk);
	if(--s->nfd > 0){	/* a dup still has it */
		unlock(&s->lk);
		sockput(s);
		return close(fd);
	}
	unlock(&s->lk);
	flush(s, 1);
	lock(&s->lk);
	s->closed = 1;
	if(s->unix && s->reading && s->readerpid > 0)	/* the pipe ends with the reader's read */
		postnote(PNPROC, s->readerpid, "cxx9: stop reading");
	unlock(&s->lk);
	if(s->dgram != nil)
		wakedgram(s);
	else if(s->ctl >= 0 && !s->listening)
		disconnect(s);
	if(s->listening){	/* a call wakes the listener */
		if(ipcmp(s->laddr, IPnoaddr) != 0)
			snprint(addr, sizeof addr, "tcp!%I!%d", s->laddr, s->port);
		else
			snprint(addr, sizeof addr, "tcp!127.0.0.1!%d", s->port);
		close(dial(addr, 0, 0, 0));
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
		v4tov6(ip, a4->addr);
		snprint(buf, n, "tcp!%I!%d", ip, nhgets(a4->port));
		return 0;
	case Afinet6:
		a6 = (Sockaddr6*)a;
		snprint(buf, n, "tcp!%I!%d", a6->addr, nhgets(a6->port));
		return 0;
	}
	return -1;
}

/* ip and port to an address of at most n bytes; its length */
static uint
ipaddr(uchar *ip, int port, Sockaddr *a, uint n)
{
	Sockaddr4 *a4;
	Sockaddr6 *a6;

	if(isv4(ip) && n >= sizeof *a4){
		a4 = (Sockaddr4*)a;
		memset(a4, 0, sizeof *a4);
		a4->family = Afinet;
		hnputs(a4->port, port);
		memmove(a4->addr, ip+IPv4off, 4);
		return sizeof *a4;
	}
	if(n >= sizeof *a6){
		a6 = (Sockaddr6*)a;
		memset(a6, 0, sizeof *a6);
		a6->family = Afinet6;
		hnputs(a6->port, port);
		memmove(a6->addr, ip, IPaddrlen);
		return sizeof *a6;
	}
	return 0;
}

/* likewise /net's names of them; nil, or no address, is 0.0.0.0 */
static uint
sockaddr(char *sys, char *port, Sockaddr *a, uint n)
{
	uchar ip[IPaddrlen];

	if(sys == nil || parseip(ip, sys) == -1 || ipcmp(ip, IPnoaddr) == 0)
		v4tov6(ip, noaddr);
	return ipaddr(ip, port != nil ? atoi(port) : 0, a, n);
}

static void
reader(void *v)
{
	Sock *s;
	uchar *b;
	int n, m, k;

	s = v;
	m = s->unix ? Nmsg : Nread;
	b = malloc(m);
	lock(&s->lk);
	s->readerpid = getpid();
	unlock(&s->lk);
	for(;;){
		lock(&s->lk);
		if(s->pushing){	/* a push stops the reader */
			unlock(&s->lk);
			break;
		}
		unlock(&s->lk);
		n = b == nil ? -1 : read(s->data, b, m);
		lock(&s->lk);
		if(n < 0 && s->pushing){
			unlock(&s->lk);
			break;
		}
		if(n <= 0 || s->closed){
			s->eof = 1;
			unlock(&s->lk);
			break;
		}
		k = s->unix ? 4 : 0;	/* a message's length */
		if(s->nbuf + k + n > s->abuf){
			s->abuf = s->nbuf + k + n + Nread;
			s->buf = realloc(s->buf, s->abuf);
			if(s->buf == nil){
				s->eof = 1;
				unlock(&s->lk);
				break;
			}
		}
		if(k)
			hnputl(s->buf + s->nbuf, n);
		memmove(s->buf + s->nbuf + k, b, n);
		s->nbuf += k + n;
		unlock(&s->lk);
	}
	lock(&s->lk);
	s->reading = 0;
	unlock(&s->lk);
	free(b);
	sockput(s);
}

/* s has a connection */
static void
connected(Sock *s, int ctl, int data)
{
	lock(&s->lk);
	s->ctl = ctl;
	s->data = data;
	unlock(&s->lk);
}

/* the program waits to receive: read the connection */
static void
startreader(Sock *s)
{
	lock(&s->lk);
	if(s->reading || s->pushing || s->eof || s->data < 0 || s->type != Sockstream && !s->unix){
		unlock(&s->lk);
		return;
	}
	s->reading = 1;
	s->ref++;
	unlock(&s->lk);
	if(__cxx_netproc(reader, s) < 0){
		lock(&s->lk);
		s->eof = 1;
		s->ref--;
		unlock(&s->lk);
	}
}

/* dials s->addr, from the address and port s is bound to */
static int
dialfrom(Sock *s, int *ctl)
{
	char buf[64], *local;

	local = buf;
	if(ipcmp(s->laddr, IPnoaddr) != 0)
		snprint(buf, sizeof buf, "%I!%d", s->laddr, s->port);
	else if(s->port != 0)
		snprint(buf, sizeof buf, "%d", s->port);
	else
		local = nil;
	return dial(s->addr, local, s->dir, ctl);
}

/* announces the address and port s is bound to; its ctl */
static int
announceat(Sock *s, char *proto)
{
	char addr[64];

	if(ipcmp(s->laddr, IPnoaddr) != 0)
		snprint(addr, sizeof addr, "%s!%I!%d", proto, s->laddr, s->port);
	else
		snprint(addr, sizeof addr, "%s!*!%d", proto, s->port);
	return announce(addr, s->dir);
}

static void
pusher(void *v)
{
	Sock *s;
	int fd;

	s = v;
	/* the reader stops at its next read or when the note interrupts it */
	while(s->reading){
		if(s->readerpid > 0)
			postnote(PNPROC, s->readerpid, "cxx9: stop reading");
		sleep(5);
	}
	fd = -1;
	if(s->nbuf == 0 && !s->eof)	/* else that was the protocol's */
		fd = s->push(s->data, s->pusharg);
	lock(&s->lk);
	if(fd >= 0){
		if(fd != s->data)
			close(s->data);
		s->data = fd;
		s->pushed = 1;
	}else{
		s->pushed = -1;
		s->eof = 1;
		s->outerr = 1;
	}
	s->pushing = 0;
	unlock(&s->lk);
	sockput(s);
}

/*
 * pushes a protocol, tls for one, onto a connected stream socket's
 * conversation, when all it has received has been taken: push runs in
 * a process of its own with the conversation's fd and returns the fd
 * that replaces it, or -1.  Until then the socket is neither readable
 * nor writable; __cxx_sockpushed tells how it went.
 */
int
__cxx_sockpush(int fd, int (*push)(int, void*), void *arg)
{
	Sock *s;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	if(s->type != Sockstream || s->data < 0)
		return seterrno(Enotconn);
	flush(s, 1);
	lock(&s->lk);
	if(s->pushing || s->nbuf > 0){
		unlock(&s->lk);
		return seterrno(Ebusy);
	}
	s->pushing = 1;
	s->pushed = 0;
	s->push = push;
	s->pusharg = arg;
	s->ref++;
	unlock(&s->lk);
	if(__cxx_netproc(pusher, s) < 0){
		lock(&s->lk);
		s->pushing = 0;
		s->ref--;
		unlock(&s->lk);
		return seterrno(Enomem);
	}
	return 0;
}

/* 1 when the push worked, 0 while it runs, -1 if it failed */
int
__cxx_sockpushed(int fd)
{
	Sock *s;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	return s->pushed;
}

static void
dialer(void *v)
{
	Sock *s;
	int ctl, data;

	s = v;
	ctl = -1;
	data = dialfrom(s, &ctl);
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
	if(s->type != Sockstream)
		return seterrno(Einval);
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
	if((data = dialfrom(s, &ctl)) < 0)
		return seterrno(Econnreset);
	s->dialed = 1;
	connected(s, ctl, data);
	return 0;
}

static void
dgramreader(void *v)
{
	Sock *s;
	Dgram *d;
	Udphdr *h;
	int n;

	s = v;
	h = malloc(Udphdrsize + Mtu);
	while(h != nil && !s->closed){
		n = read(s->data, h, Udphdrsize + Mtu);
		if((n -= Udphdrsize) < 0){
			if(!s->closed)
				sleep(10);
			continue;
		}
		lock(&s->lk);
		if(!s->closed && s->ndgram < Ndgram){
			d = &s->dgram[(s->dgram0 + s->ndgram) % Ndgram];
			ipmove(d->ip, h->raddr);
			memmove(d->port, h->rport, sizeof d->port);
			d->n = n;
			memmove(d->data, (uchar*)h + Udphdrsize, n);
			s->ndgram++;
		}
		unlock(&s->lk);
	}
	free(h);
	sockput(s);
}

/* announce s's port, or any port if it is 0, and take what comes there */
static int
udpbind(Sock *s)
{
	char data[NETPATHLEN+8];
	int ctl;

	if(s->dgram != nil)
		return seterrno(Einval);
	if((ctl = announceat(s, "udp")) < 0)
		return seterrno(Eaddrinuse);
	snprint(data, sizeof data, "%s/data", s->dir);
	if(fprint(ctl, "headers") < 0 || (s->data = open(data, ORDWR)) < 0){
		close(ctl);
		return seterrno(Eio);
	}
	s->ctl = ctl;
	if((s->dgram = malloc(Ndgram * sizeof(Dgram))) == nil)
		return seterrno(Enomem);
	lock(&s->lk);
	s->ref++;
	unlock(&s->lk);
	if(__cxx_netproc(dgramreader, s) < 0){
		sockput(s);
		return seterrno(Enomem);
	}
	return 0;
}

int
__cxx_bind(int fd, const Sockaddr *a, uint)
{
	Sock *s;
	uchar *ip;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	if(a->family != Afinet)
		return seterrno(Eafnosupport);
	ip = (uchar*)((const Sockaddr4*)a)->addr;
	ipmove(s->laddr, IPnoaddr);
	if(memcmp(ip, noaddr, sizeof noaddr) != 0)
		v4tov6(s->laddr, ip);
	s->port = nhgets((uchar*)((const Sockaddr4*)a)->port);
	if(s->type == Sockdgram)
		return udpbind(s);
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

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	if(s->type != Sockstream)
		return seterrno(Einval);
	if((s->ctl = announceat(s, "tcp")) < 0)
		return seterrno(Eaddrinuse);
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
	__cxx_netflush();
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
		if(ni != nil)
			*n = sockaddr(ni->rsys, ni->rserv, a, *n);
		else
			*n = 0;
	}
	if(ni != nil)
		snprint(c->dir, sizeof c->dir, "%s", ni->dir);
	freenetconninfo(ni);
	connected(c, ctl, data);
	return cfd;
}

long
__cxx_send(int fd, const void *b, long n, int flags)
{
	Sock *s;
	Msghdr m;
	Iovec v;
	long r;
	int hold;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	if(s->unix){
		memset(&m, 0, sizeof m);
		v.base = (void*)b;
		v.len = n;
		m.iov = &v;
		m.iovlen = 1;
		return sendmsg(fd, &m, flags);
	}
	if(s->type != Sockstream || s->data < 0)
		return seterrno(Enotconn);
	while(s->pushing){
		if(s->nonblock)
			return seterrno(Eagain);
		sleep(5);
	}
	if(__cxx_netbatch && s->out == nil)
		s->out = malloc(Nout);
	hold = __cxx_netbatch && s->out != nil && n <= Nout;
	if(!hold || s->nout + n > Nout)
		flush(s, !s->nonblock);
	if(s->outerr)
		return seterrno(Epipe);
	if(hold && s->nout + n <= Nout){
		memmove(s->out + s->nout, b, n);
		s->nout += n;
		return n;
	}
	if(s->nonblock && n > 0){
		if(s->nout > 0 || (r = room(s, n)) <= 0)
			return seterrno(Eagain);
		if(n > r)
			n = r;
	}
	if((r = put(s, b, n)) < 0)
		return seterrno(Epipe);
	return r;
}

long
recvfrom(int fd, void *b, long n, int flags, Sockaddr *a, uint *len)
{
	Sock *s;
	Dgram *d;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	if(s->type == Sockstream)
		return __cxx_recv(fd, b, n, flags);
	for(;;){
		lock(&s->lk);
		if(s->ndgram > 0)
			break;
		unlock(&s->lk);
		if(s->nonblock)
			return seterrno(Eagain);
		sleep(5);
	}
	d = &s->dgram[s->dgram0];
	if(n > d->n)
		n = d->n;	/* the rest is lost */
	memmove(b, d->data, n);
	if(a != nil && len != nil)
		*len = ipaddr(d->ip, nhgets(d->port), a, *len);
	s->dgram0 = (s->dgram0 + 1) % Ndgram;
	s->ndgram--;
	unlock(&s->lk);
	return n;
}

long
sendto(int fd, const void *b, long n, int flags, const Sockaddr *a, uint)
{
	Sock *s;
	Udphdr *h;
	long r;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	if(s->type == Sockstream)
		return __cxx_send(fd, b, n, flags);
	if(a == nil || a->family != Afinet)
		return seterrno(Eafnosupport);
	if(n > Mtu)
		return seterrno(Emsgsize);
	if(s->dgram == nil && udpbind(s) < 0)
		return -1;
	if((h = mallocz(Udphdrsize + n, 1)) == nil)
		return seterrno(Enomem);
	ipmove(h->laddr, s->laddr);
	v4tov6(h->raddr, (uchar*)((const Sockaddr4*)a)->addr);
	memmove(h->rport, ((const Sockaddr4*)a)->port, sizeof h->rport);
	memmove((uchar*)h + Udphdrsize, b, n);
	r = write(s->data, h, Udphdrsize + n);
	free(h);
	return r < 0 ? seterrno(Eio) : n;
}

long
__cxx_recv(int fd, void *b, long n, int flags)
{
	Sock *s;
	Msghdr m;
	Iovec v;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	if(s->unix){
		memset(&m, 0, sizeof m);
		v.base = b;
		v.len = n;
		m.iov = &v;
		m.iovlen = 1;
		return recvmsg(fd, &m, flags);
	}
	if(s->type != Sockstream)
		return recvfrom(fd, b, n, 0, nil, nil);
	if(s->data < 0)
		return seterrno(Enotconn);
	__cxx_netflush();
	for(;;){
		startreader(s);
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

static long srvseq;

/* posts fd in /srv as a record of a message */
static int
post(Rec *r, int fd)
{
	char buf[8+Nsrvname];
	int sfd;

	snprint(r->name, sizeof r->name, "cxx9.%d.%d", getpid(), ainc(&srvseq));
	snprint(buf, sizeof buf, "/srv/%s", r->name);
	if((sfd = create(buf, OWRITE, 0600)) < 0)
		return -1;
	if(fprint(sfd, "%d", fd) < 0){
		close(sfd);
		remove(buf);
		return -1;
	}
	close(sfd);
	return 0;
}

/* the fd of a record of a message */
static int
take(Rec *r)
{
	char buf[8+Nsrvname];
	int fd;

	r->name[Nsrvname-1] = 0;
	if(r->kind == 's')
		return strcmp(r->name, "0") == 0 ? shm_open(nil, 0100, 0) : __cxx_shmrecv(strtoull(r->name, nil, 16));
	snprint(buf, sizeof buf, "/srv/%s", r->name);
	if((fd = open(buf, ORDWR)) < 0 && (fd = open(buf, OREAD)) < 0)
		fd = open(buf, OWRITE);
	remove(buf);
	if(fd < 0)
		return seterrno(Ebadf);
	if(r->kind == 'u')
		return unixsock(Sockseqpacket, fd);
	return fd;
}

/* what a record held, when the message is not sent */
static void
unpost(Rec *r)
{
	char buf[8+Nsrvname];

	if(r->kind == 's'){
		if(strcmp(r->name, "0") != 0)
			closesocket(__cxx_shmrecv(strtoull(r->name, nil, 16)));
		return;
	}
	snprint(buf, sizeof buf, "/srv/%s", r->name);
	remove(buf);
}

/* a message: the number of fds, their records, what is sent */
long
sendmsg(int fd, const Msghdr *m, int)
{
	Sock *s, *fs;
	Cmsghdr *c;
	Rec *r;
	uchar *b, *p;
	int *fds, nfd, npost, i, ok;
	usize n, cl;
	long w;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	if(!s->unix)
		return seterrno(Einval);
	nfd = 0;
	fds = nil;
	if(m->control != nil && m->controllen >= sizeof(Cmsghdr)){
		c = m->control;
		cl = c->len < m->controllen ? c->len : m->controllen;
		if(c->level == Solsocket && c->type == Scmrights && cl > sizeof(Cmsghdr)){
			fds = (int*)(c + 1);
			nfd = (cl - sizeof(Cmsghdr)) / sizeof(int);
		}
	}
	n = 0;
	for(i = 0; i < m->iovlen; i++)
		n += m->iov[i].len;
	if(nfd > 255 || 1 + nfd*sizeof(Rec) + n > Nmsg)
		return seterrno(Emsgsize);
	if((b = malloc(1 + nfd*sizeof(Rec) + n)) == nil)
		return seterrno(Enomem);
	b[0] = nfd;
	r = (Rec*)(b + 1);
	ok = 1;
	for(npost = 0; npost < nfd && ok; npost++){
		i = npost;
		memset(&r[i], 0, sizeof r[i]);
		if(__cxx_isshm(fds[i])){
			r[i].kind = 's';
			snprint(r[i].name, sizeof r[i].name, "%llux", __cxx_shmsend(fds[i]));
		}else if((fs = getsock(fds[i])) != nil && fs->unix){
			r[i].kind = 'u';
			ok = post(&r[i], fs->data) == 0;
		}else{
			r[i].kind = 'f';
			ok = post(&r[i], fds[i]) == 0;
		}
	}
	p = (uchar*)(r + nfd);
	for(i = 0; i < m->iovlen; i++){
		memmove(p, m->iov[i].base, m->iov[i].len);
		p += m->iov[i].len;
	}
	w = ok ? write(s->data, b, p - b) : -1;
	if(w != p - b)
		while(--npost >= 0)
			unpost(&r[npost]);
	free(b);
	if(!ok)
		return seterrno(Ebadf);
	if(w != p - b)
		return seterrno(Epipe);
	return n;
}

long
recvmsg(int fd, Msghdr *m, int flags)
{
	Sock *s;
	Cmsghdr *c;
	Rec *r;
	uchar *b, *p;
	int *fds, nfd, i, nfit, f;
	long len, n, k;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	if(!s->unix)
		return seterrno(Einval);
	for(;;){
		startreader(s);
		lock(&s->lk);
		if(s->nbuf > 0)
			break;
		if(s->eof){
			unlock(&s->lk);
			return 0;
		}
		unlock(&s->lk);
		if(s->nonblock || flags & Msgdontwait)
			return seterrno(Eagain);
		sleep(5);
	}
	/* take the message out of the buffer */
	len = nhgetl(s->buf);
	b = malloc(len > 0 ? len : 1);
	if(b != nil)
		memmove(b, s->buf + 4, len);
	s->nbuf -= 4 + len;
	memmove(s->buf, s->buf + 4 + len, s->nbuf);
	unlock(&s->lk);
	if(b == nil)
		return seterrno(Enomem);
	m->flags = 0;
	nfd = len > 0 ? b[0] : 0;
	if(len < 1 + nfd*sizeof(Rec)){
		free(b);
		return seterrno(Eio);
	}
	r = (Rec*)(b + 1);
	nfit = 0;
	fds = nil;
	if(nfd > 0 && m->control != nil && m->controllen > sizeof(Cmsghdr)){
		c = m->control;
		nfit = (m->controllen - sizeof(Cmsghdr)) / sizeof(int);
		fds = (int*)(c + 1);
	}
	k = 0;
	for(i = 0; i < nfd; i++){
		f = take(&r[i]);
		if(i < nfit && f >= 0)
			fds[k++] = f;
		else{
			if(f >= 0)
				closesocket(f);
			m->flags |= Msgctrunc;
		}
	}
	if(m->control != nil){
		if(k > 0){
			c = m->control;
			c->len = sizeof(Cmsghdr) + k*sizeof(int);
			c->level = Solsocket;
			c->type = Scmrights;
			m->controllen = (c->len + sizeof(usize) - 1) & ~(sizeof(usize) - 1);
		}else
			m->controllen = 0;
	}
	p = (uchar*)(r + nfd);
	len -= p - b;
	n = 0;
	for(i = 0; i < m->iovlen && n < len; i++){
		k = len - n;
		if(k > m->iov[i].len)
			k = m->iov[i].len;
		memmove(m->iov[i].base, p + n, k);
		n += k;
	}
	if(n < len)
		m->flags |= Msgtrunc;
	free(b);
	return n;
}

/* nfd, a dup of fd, names fd's socket or shared memory too */
int
__cxx_fddup(int fd, int nfd)
{
	Sock *s;

	if(__cxx_isshm(fd))
		return __cxx_shmdup(fd, nfd);
	if((s = getsock(fd)) == nil)
		return nfd;
	if(nfd >= Nsock){
		close(nfd);
		return seterrno(Emfile);
	}
	lock(&s->lk);
	s->nfd++;
	s->ref++;
	unlock(&s->lk);
	lock(&tablock);
	socks[nfd] = s;
	unlock(&tablock);
	return nfd;
}

static int
readable(Sock *s)
{
	int r;

	lock(&s->lk);
	if(s->type == Sockdgram)
		r = s->ndgram > 0;
	else if(s->listening)
		r = s->ncall > 0;
	else
		r = s->nbuf > 0 || s->eof;
	unlock(&s->lk);
	return r;
}

/* a send of as much as a socket holds would be taken, or fail */
static int
writable(Sock *s)
{
	if(s->type == Sockdgram || s->unix)	/* a pipe's writes wait for nothing */
		return 1;
	if(!s->dialed || s->pushing || s->data < 0)
		return s->dialed && !s->pushing;
	flush(s, 0);
	return s->nout == 0 && room(s, Nout) >= Nout;
}

/* the sets are of Nsock bits; us is the longest to wait, -1 for no limit */
int
__cxx_select(int nfd, uvlong *r, uvlong *w, uvlong *e, vlong us)
{
	uvlong ro[Nsock/64], wo[Nsock/64], rd, wr, bit;
	Sock *s;
	vlong end;
	int fd, i, k;

	__cxx_netflush();
	if(nfd > Nsock)
		nfd = Nsock;
	end = nsec() + us*1000;
	for(;;){
		memset(ro, 0, sizeof ro);
		memset(wo, 0, sizeof wo);
		k = 0;
		for(fd = 0; fd < nfd; fd++){
			i = fd/64;
			bit = 1ULL<<fd%64;
			rd = r != nil ? r[i] & bit : 0;
			wr = w != nil ? w[i] & bit : 0;
			if((rd | wr) == 0)
				continue;
			if((s = getsock(fd)) == nil){
				if(fd == 0 && rd && __cxx_stdinready != nil && __cxx_stdinready()){
					ro[i] |= bit;
					k++;
				}
				continue;
			}
			if(rd)
				startreader(s);
			if(rd && readable(s)){
				ro[i] |= bit;
				k++;
			}
			if(wr && writable(s)){
				wo[i] |= bit;
				k++;
			}
		}
		if(k > 0 || (us >= 0 && nsec() >= end))
			break;
		sleep(5);
	}
	if(r != nil)
		memmove(r, ro, sizeof ro);
	if(w != nil)
		memmove(w, wo, sizeof wo);
	if(e != nil)
		memset(e, 0, sizeof ro);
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
		startreader(s);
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
	void *p;
	int v;

	if(cmd == Fdupfd || cmd == Fdupfdcloexec){
		if((v = dup(fd, -1)) < 0)
			return seterrno(Ebadf);
		return __cxx_fddup(fd, v);
	}
	/* a file's: no flags, close-on-exec is fixed at open; locks in flock.c */
	if((s = getsock(fd)) == nil){
		switch(cmd){
		case Fgetlk:
		case Fsetlk:
		case Fsetlkw:
			va_start(arg, cmd);
			p = va_arg(arg, void*);
			va_end(arg);
			return __cxx_filelock(fd, cmd, p);
		case Fgetfd:
		case Fsetfd:
		case Fgetfl:
		case Fsetfl:
			return 0;
		}
		return seterrno(Einval);
	}
	switch(cmd){
	case Fgetfd:
	case Fsetfd:
		return 0;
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

/* SO_ERROR tells how a connect that did not wait ended; others are 0 */
int
getsockopt(int fd, int level, int opt, int *v, uint *n)
{
	Sock *s;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	if(v == nil || n == nil || *n < sizeof *v)
		return seterrno(Einval);
	*v = 0;
	*n = sizeof *v;
	if(level == Solsocket && opt == Soerror && s->dialed && s->data < 0)
		*v = Econnrefused;
	return 0;
}

static int
sockname(int fd, Sockaddr *a, uint *n, int remote)
{
	NetConnInfo *ni;
	Sock *s;
	char addr[64], port[16];

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	if(remote && s->data < 0)
		return seterrno(Enotconn);
	ni = nil;
	if(s->ctl >= 0)
		ni = getnetconninfo(s->dir, -1);
	if(ni == nil){
		snprint(port, sizeof port, "%d", s->port);
		snprint(addr, sizeof addr, "%I", s->laddr);
		*n = sockaddr(addr, port, a, *n);
	}else if(remote)
		*n = sockaddr(ni->rsys, ni->rserv, a, *n);
	else
		*n = sockaddr(ni->lsys, ni->lserv, a, *n);
	freenetconninfo(ni);
	return 0;
}

int
getsockname(int fd, Sockaddr *a, uint *n)
{
	return sockname(fd, a, n, 0);
}

int
getpeername(int fd, Sockaddr *a, uint *n)
{
	return sockname(fd, a, n, 1);
}

int
shutdown(int fd, int)
{
	Sock *s;

	if((s = getsock(fd)) == nil)
		return seterrno(Ebadf);
	flush(s, 1);
	if(s->ctl >= 0 && !s->listening && s->type == Sockstream)
		disconnect(s);
	return 0;
}

static Addrinfo*
newinfo(char *sys, char *port, int type)
{
	Addrinfo *ai;

	if((ai = mallocz(sizeof *ai + sizeof(Sockaddr6), 1)) == nil)
		return nil;
	ai->addr = (Sockaddr*)(ai+1);
	ai->addrlen = sockaddr(sys, port, ai->addr, sizeof(Sockaddr6));
	ai->family = ai->addr->family;
	ai->socktype = type;
	ai->protocol = type == Sockdgram ? Protocoludp : Protocoltcp;
	return ai;
}

/*
 * An address needs no asking; names go through cs: "tcp!host!port"
 * gives "/net/tcp/clone addr!port" lines.
 */
int
getaddrinfo(const char *h, const char *serv, const Addrinfo *hints, Addrinfo **res)
{
	Addrinfo *ai, **l;
	uchar ip[IPaddrlen];
	char q[256], line[256], *p, *port, *e;
	int fd, n, type, family, flags;

	*res = nil;
	type = Sockstream;
	family = Afunspec;
	flags = 0;
	if(hints != nil){
		if(hints->socktype != 0)
			type = hints->socktype;
		family = hints->family;
		flags = hints->flags;
	}
	if(family != Afunspec && family != Afinet && family != Afinet6)
		return Eaifamily;
	if(serv == nil || *serv == 0)
		serv = "0";
	strtoul((char*)serv, &e, 10);
	if(h == nil || *h == 0)
		h = flags & Aipassive ? "0.0.0.0" : "127.0.0.1";
	if(*e == 0 && parseip(ip, (char*)h) != -1){
		if(family != Afunspec && family != (isv4(ip) ? Afinet : Afinet6))
			return Eainoname;
		*res = newinfo((char*)h, (char*)serv, type);
		return *res != nil ? 0 : Eaimemory;
	}
	if(flags & Ainumerichost)
		return Eainoname;
	snprint(q, sizeof q, "%s!%s!%s", type == Sockdgram ? "udp" : "tcp", h, serv);
	if((fd = open("/net/cs", ORDWR)) < 0)
		return Eaifail;
	if(write(fd, q, strlen(q)) < 0){
		close(fd);
		return Eainoname;
	}
	seek(fd, 0, 0);
	l = res;
	while((n = read(fd, line, sizeof line - 1)) > 0){
		line[n] = 0;
		if((p = strchr(line, ' ')) == nil)
			continue;
		if((port = strchr(++p, '!')) == nil)
			continue;
		*port++ = 0;
		if((ai = newinfo(p, port, type)) == nil)
			break;
		if(family != Afunspec && family != ai->family){
			free(ai);
			continue;
		}
		*l = ai;
		l = &ai->next;
	}
	close(fd);
	return *res != nil ? 0 : Eainoname;
}

/* the numbers, never names */
int
getnameinfo(const Sockaddr *a, uint, char *h, uint hn, char *serv, uint sn, int)
{
	uchar ip[IPaddrlen], *port;

	if(!fmtdone){
		fmtinstall('I', eipfmt);
		fmtdone = 1;
	}
	switch(a->family){
	case Afinet:
		v4tov6(ip, (uchar*)((const Sockaddr4*)a)->addr);
		port = (uchar*)((const Sockaddr4*)a)->port;
		break;
	case Afinet6:
		ipmove(ip, (uchar*)((const Sockaddr6*)a)->addr);
		port = (uchar*)((const Sockaddr6*)a)->port;
		break;
	default:
		return Eaifamily;
	}
	if(h != nil && hn > 0)
		snprint(h, hn, "%I", ip);
	if(serv != nil && sn > 0)
		snprint(serv, sn, "%d", nhgets(port));
	return 0;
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
gai_strerror(int e)
{
	switch(e){
	case Eainoname:
		return "no such name";
	case Eaifamily:
		return "address family not supported";
	case Eaimemory:
		return "no memory";
	}
	return "cannot translate the address (cs)";
}

static uchar v6loopback[IPaddrlen] = { [15] 1 };

/* an entry an address of /net/ipifc's */
int
getifaddrs(Ifaddrs **p)
{
	Ipifc *all, *ifc;
	Iplifc *l, *next;
	Ifaddrs *f;
	uchar ip[IPaddrlen];
	int i, v4;

	*p = nil;
	all = readipifc(nil, nil, -1);
	for(ifc = all; ifc != nil; ifc = ifc->next)
		for(l = ifc->lifc; l != nil; l = l->next){
			f = mallocz(sizeof *f, 1);
			if(f == nil)
				break;
			strecpy(f->dev, f->dev+sizeof f->dev, ifc->dev);
			f->name = f->dev;
			v4 = isv4(l->ip);
			f->flags = Iffup;
			f->addr = &f->a[0].a;
			ipaddr(l->ip, 0, f->addr, sizeof f->a[0]);
			ipmove(ip, l->mask);
			if(v4)
				memmove(ip, v4prefix, IPv4off);
			f->mask = &f->a[1].a;
			ipaddr(ip, 0, f->mask, sizeof f->a[1]);
			if(v4 && l->ip[IPv4off] == 127 || ipcmp(l->ip, v6loopback) == 0)
				f->flags |= Iffloopback;
			else if(v4){
				for(i = 0; i < IPaddrlen; i++)
					ip[i] = l->ip[i] | ~l->mask[i];
				f->flags |= Iffbroadcast;
				f->broad = &f->a[2].a;
				ipaddr(ip, 0, f->broad, sizeof f->a[2]);
			}
			f->next = *p;
			*p = f;
		}
	for(; all != nil; all = ifc){
		ifc = all->next;
		for(l = all->lifc; l != nil; l = next){
			next = l->next;
			free(l);
		}
		free(all);
	}
	return 0;
}

void
freeifaddrs(Ifaddrs *f)
{
	Ifaddrs *next;

	for(; f != nil; f = next){
		next = f->next;
		free(f);
	}
}

/* arpa/inet.h: IPv4 is four numbers */
int
inet_pton(int family, const char *s, void *a)
{
	uchar ip[IPaddrlen];
	char *p;
	int n;

	if(family != Afinet && family != Afinet6)
		return seterrno(Eafnosupport);
	/* parseip takes 127.1 too */
	n = 0;
	for(p = (char*)s; (p = strchr(p, '.')) != nil; p++)
		n++;
	if((strchr((char*)s, ':') == nil) != (family == Afinet) || family == Afinet && n != 3
	|| parseip(ip, (char*)s) == -1)
		return 0;
	if(family == Afinet)
		memmove(a, ip+IPv4off, IPv4addrlen);
	else
		ipmove(a, ip);
	return 1;
}

u32int
inet_addr(const char *s)
{
	u32int a;

	if(inet_pton(Afinet, s, &a) != 1)
		return ~0;
	return a;
}

const char*
inet_ntop(int family, const void *a, char *s, uint n)
{
	const uchar *p;

	p = a;
	if(family == Afinet)
		snprint(s, n, "%d.%d.%d.%d", p[0], p[1], p[2], p[3]);
	else if(family == Afinet6){
		if(!fmtdone){
			fmtinstall('I', eipfmt);
			fmtdone = 1;
		}
		snprint(s, n, "%I", p);
	}else{
		seterrno(Eafnosupport);
		return nil;
	}
	return s;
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
