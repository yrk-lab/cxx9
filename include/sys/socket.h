/*
 * POSIX sys/socket.h: TCP and UDP over /net, and Unix socket pairs,
 * which pass fds (rt/net.c).  Other headers of this
 * directory that belong with it: netinet/in.h, arpa/inet.h, netdb.h,
 * sys/select.h and sys/ioctl.h.  They ask for no other header here, so
 * a C program with another C library can use them too.
 *
 * Plan 9's libc has a bind, a listen and an accept, and libthread a send
 * and a recv: these are __cxx_bind and so on, by macros in C and
 * overloads in C++.  close must know sockets, so it is closesocket: by
 * a macro in C, and in C++ by unistd.h's name for it.
 */
#ifndef __CXX_SYS_SOCKET_H
#define __CXX_SYS_SOCKET_H

typedef unsigned int	socklen_t;
typedef unsigned short	sa_family_t;

#define AF_UNSPEC	0
#define AF_UNIX	1
#define AF_LOCAL	AF_UNIX
#define AF_INET	2
#define AF_INET6	10
#define PF_UNSPEC	AF_UNSPEC
#define PF_UNIX	AF_UNIX
#define PF_LOCAL	AF_UNIX
#define PF_INET	AF_INET
#define PF_INET6	AF_INET6
#define SOMAXCONN	128	/* listen: announce takes no backlog */
#define SOCK_STREAM	1
#define SOCK_DGRAM	2
#define SOCK_SEQPACKET	5
#define SOCK_NONBLOCK	04000
#define SOCK_CLOEXEC	02000000
#define SOL_SOCKET	1
#define SO_REUSEADDR	2
#define SO_ERROR	4
#define SO_BROADCAST	6
#define SO_KEEPALIVE	9
#define SO_LINGER	13
#define SO_REUSEPORT	15
#define MSG_CTRUNC	0x8
#define MSG_TRUNC	0x20
#define MSG_DONTWAIT	0x40
#define MSG_NOSIGNAL	0x4000
#define SCM_RIGHTS	1
#define SHUT_RD	0
#define SHUT_WR	1
#define SHUT_RDWR	2

#include <fcntl.h>
#include <sys/uio.h>
/* as with glibc, which has it through sys/types.h: curl needs fd_set */
#include <sys/select.h>

#ifdef __cplusplus
extern "C" {
#endif
struct sockaddr {
	sa_family_t	sa_family;
	char	sa_data[14];
};

struct sockaddr_storage {
	sa_family_t	ss_family;
	char	ss_data[126];
};

struct msghdr {
	void	*msg_name;
	socklen_t	msg_namelen;
	struct iovec	*msg_iov;
	size_t	msg_iovlen;
	void	*msg_control;
	size_t	msg_controllen;
	int	msg_flags;
};

struct cmsghdr {
	size_t	cmsg_len;
	int	cmsg_level;
	int	cmsg_type;
};

#define CMSG_ALIGN(n)	(((n) + sizeof(size_t) - 1) & ~(sizeof(size_t) - 1))
#define CMSG_SPACE(n)	(sizeof(struct cmsghdr) + CMSG_ALIGN(n))
#define CMSG_LEN(n)	(sizeof(struct cmsghdr) + (n))
#define CMSG_DATA(c)	((unsigned char*)((struct cmsghdr*)(c) + 1))
#define CMSG_FIRSTHDR(m)	((m)->msg_controllen >= sizeof(struct cmsghdr) ? \
	(struct cmsghdr*)(m)->msg_control : (struct cmsghdr*)0)
/* one header is all a message carries */
#define CMSG_NXTHDR(m, c)	((struct cmsghdr*)0)

int	socket(int, int, int);
int	socketpair(int, int, int, int*);
long	sendmsg(int, const struct msghdr*, int);
long	recvmsg(int, struct msghdr*, int);
int	connect(int, const struct sockaddr*, socklen_t);
int	shutdown(int, int);
int	setsockopt(int, int, int, const void*, socklen_t);
int	getsockopt(int, int, int, void*, socklen_t*);
int	getsockname(int, struct sockaddr*, socklen_t*);
int	getpeername(int, struct sockaddr*, socklen_t*);
long	sendto(int, const void*, long, int, const struct sockaddr*, socklen_t);
long	recvfrom(int, void*, long, int, struct sockaddr*, socklen_t*);
int	closesocket(int);
int	__cxx_bind(int, const struct sockaddr*, socklen_t);
int	__cxx_listen(int, int);
int	__cxx_accept(int, struct sockaddr*, socklen_t*);
long	__cxx_send(int, const void*, long, int);
long	__cxx_recv(int, void*, long, int);
/* not POSIX: push a protocol, such as tls, onto a connection (rt/net.c) */
int	__cxx_sockpush(int, int (*)(int, void*), void*);
int	__cxx_sockpushed(int);
#ifdef __cplusplus
}

inline int
bind(int fd, const struct sockaddr *a, socklen_t n)
{
	return __cxx_bind(fd, a, n);
}

inline int
listen(int fd, int n)
{
	return __cxx_listen(fd, n);
}

inline int
accept(int fd, struct sockaddr *a, socklen_t *n)
{
	return __cxx_accept(fd, a, n);
}

inline long
send(int fd, const void *b, long n, int flags)
{
	return __cxx_send(fd, b, n, flags);
}

inline long
recv(int fd, void *b, long n, int flags)
{
	return __cxx_recv(fd, b, n, flags);
}
#else
#define bind	__cxx_bind
#define listen	__cxx_listen
#define accept	__cxx_accept
#define send	__cxx_send
#define recv	__cxx_recv
#define close	closesocket
#endif

#endif
