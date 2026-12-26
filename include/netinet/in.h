/* POSIX netinet/in.h (rt/net.c) */
#ifndef __CXX_NETINET_IN_H
#define __CXX_NETINET_IN_H
#include <sys/socket.h>

typedef unsigned short	in_port_t;
typedef unsigned int	in_addr_t;

#define IPPROTO_TCP	6
#define IPPROTO_IPV6	41
#define IPV6_V6ONLY	26
#define INADDR_ANY	0

/* in extern "C", where clang lays structures out as 6c does */
#ifdef __cplusplus
extern "C" {
#endif
struct in_addr {
	in_addr_t	s_addr;
};

struct sockaddr_in {
	sa_family_t	sin_family;
	in_port_t	sin_port;
	struct in_addr	sin_addr;
	char	sin_zero[8];
};

struct in6_addr {
	unsigned char	s6_addr[16];
};

struct sockaddr_in6 {
	sa_family_t	sin6_family;
	in_port_t	sin6_port;
	unsigned int	sin6_flowinfo;
	struct in6_addr	sin6_addr;
	unsigned int	sin6_scope_id;
};

extern const struct in6_addr	in6addr_any;
unsigned int	htonl(unsigned int);
unsigned short	htons(unsigned short);
unsigned int	ntohl(unsigned int);
unsigned short	ntohs(unsigned short);
#ifdef __cplusplus
}
#endif

#endif
