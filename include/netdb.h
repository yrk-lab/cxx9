/* POSIX netdb.h: names through /net/cs (rt/net.c) */
#ifndef __CXX_NETDB_H
#define __CXX_NETDB_H
#include <netinet/in.h>

#define AI_PASSIVE	1
#define AI_V4MAPPED	8
#define AI_ADDRCONFIG	0x20
#define NI_MAXHOST	1025
#define NI_NUMERICHOST	1
#define EAI_FAIL	(-4)

#ifdef __cplusplus
extern "C" {
#endif
struct addrinfo {
	int	ai_flags;
	int	ai_family;
	int	ai_socktype;
	int	ai_protocol;
	socklen_t	ai_addrlen;
	struct sockaddr	*ai_addr;
	char	*ai_canonname;
	struct addrinfo	*ai_next;
};

int	getaddrinfo(const char*, const char*, const struct addrinfo*, struct addrinfo**);
void	freeaddrinfo(struct addrinfo*);
const char	*gai_strerror(int);
#ifdef __cplusplus
}
#endif

#endif
