/*
 * POSIX sys/select.h: select waits for sockets only, looking at them
 * every 5 ms (rt/net.c).  It is inline because struct timeval is not the
 * same in every C library that uses this header.
 */
#ifndef __CXX_SYS_SELECT_H
#define __CXX_SYS_SELECT_H
#include <sys/time.h>

#define FD_SETSIZE	64

typedef struct {
	unsigned long long	bits;
} fd_set;

#define FD_ZERO(s)	((s)->bits = 0)
#define FD_SET(fd, s)	((s)->bits |= 1ULL<<(fd))
#define FD_CLR(fd, s)	((s)->bits &= ~(1ULL<<(fd)))
#define FD_ISSET(fd, s)	(((s)->bits>>(fd)) & 1)

#ifdef __cplusplus
extern "C"
#endif
int	__cxx_select(int, fd_set*, fd_set*, fd_set*, long long);	/* us, -1 for no limit */

#ifdef __cplusplus
inline int
#else
static int
#endif
select(int n, fd_set *r, fd_set *w, fd_set *e, struct timeval *t)
{
	return __cxx_select(n, r, w, e, t == 0 ? -1 : t->tv_sec*1000000LL + t->tv_usec);
}

#endif
