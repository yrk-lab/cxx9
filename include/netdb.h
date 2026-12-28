/* POSIX netdb.h: names through /net/cs (rt/net.c) */
#ifndef __CXX_NETDB_H
#define __CXX_NETDB_H
#include <netinet/in.h>

#define AI_PASSIVE	1
#define AI_NUMERICHOST	4
#define AI_V4MAPPED	8
#define AI_ADDRCONFIG	0x20
#define AI_NUMERICSERV	0x400
#define NI_MAXHOST	1025
#define NI_MAXSERV	32
#define NI_NUMERICHOST	1
#define NI_NUMERICSERV	2
#define EAI_NONAME	(-2)
#define EAI_FAIL	(-4)
#define EAI_FAMILY	(-6)
#define EAI_MEMORY	(-10)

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

/* no gethostbyname: getaddrinfo instead */
struct hostent {
	char	*h_name;
	char	**h_aliases;
	int	h_addrtype;
	int	h_length;
	char	**h_addr_list;
};

int	getaddrinfo(const char*, const char*, const struct addrinfo*, struct addrinfo**);
void	freeaddrinfo(struct addrinfo*);
const char	*gai_strerror(int);
int	getnameinfo(const struct sockaddr*, socklen_t, char*, socklen_t, char*, socklen_t, int);	/* numbers only */
#ifdef __cplusplus
}
#endif

#endif
