/* POSIX netinet/in.h (rt/net.c) */
#ifndef __CXX_NETINET_IN_H
#define __CXX_NETINET_IN_H
#include <sys/socket.h>

typedef unsigned short	in_port_t;
typedef unsigned int	in_addr_t;

#define IPPROTO_IP	0
#define IPPROTO_TCP	6
#define IPPROTO_UDP	17
#define IPPROTO_IPV6	41
#define IPV6_V6ONLY	26
#define INADDR_ANY	0
#define INADDR_BROADCAST	0xffffffffu
#define INADDR_NONE	0xffffffffu
#define INADDR_LOOPBACK	0x7f000001u
#define INET_ADDRSTRLEN	16
#define INET6_ADDRSTRLEN	46

/* packed, as C++ has them: 6c would make an in_addr 8 bytes */
#ifndef __cplusplus
#pragma pack on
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
#ifndef __cplusplus
#pragma pack off
#endif

#define IN6_IS_ADDR_LINKLOCAL(a)	((a)->s6_addr[0] == 0xfe && ((a)->s6_addr[1] & 0xc0) == 0x80)

#ifdef __cplusplus
extern "C" {
#endif
extern const struct in6_addr	in6addr_any;
unsigned int	htonl(unsigned int);
unsigned short	htons(unsigned short);
unsigned int	ntohl(unsigned int);
unsigned short	ntohs(unsigned short);
#ifdef __cplusplus
}
#endif

#endif
