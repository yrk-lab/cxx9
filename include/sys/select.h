/*
 * POSIX sys/select.h: select waits for sockets, looking at them
 * every 5 ms, and for standard input if the program has a
 * __cxx_stdinready (rt/net.c); no other file is ever ready.  It is inline because struct timeval is not the
 * same in every C library that uses this header.
 */
#ifndef __CXX_SYS_SELECT_H
#define __CXX_SYS_SELECT_H
#include <sys/time.h>

#define FD_SETSIZE	1024

typedef struct {
	unsigned long long	bits[FD_SETSIZE/64];
} fd_set;

#define FD_ZERO(s)	__cxx_fdzero(s)
#define FD_SET(fd, s)	((s)->bits[(fd)/64] |= 1ULL<<(fd)%64)
#define FD_CLR(fd, s)	((s)->bits[(fd)/64] &= ~(1ULL<<(fd)%64))
#define FD_ISSET(fd, s)	((int)((s)->bits[(fd)/64]>>(fd)%64) & 1)

#ifdef __cplusplus
extern "C"
#endif
int	__cxx_select(int, fd_set*, fd_set*, fd_set*, long long);	/* us, -1 for no limit */

#ifdef __cplusplus
inline void
#else
static void
#endif
__cxx_fdzero(fd_set *s)
{
	int i;

	for(i = 0; i < FD_SETSIZE/64; i++)
		s->bits[i] = 0;
}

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
