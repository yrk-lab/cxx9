/* POSIX arpa/inet.h: addresses as text (rt/net.c) */
#ifndef __CXX_ARPA_INET_H
#define __CXX_ARPA_INET_H
#include <netinet/in.h>

#ifdef __cplusplus
extern "C" {
#endif
in_addr_t	inet_addr(const char*);
const char	*inet_ntop(int, const void*, char*, socklen_t);
int	inet_pton(int, const char*, void*);
#ifdef __cplusplus
}
#endif

#endif
