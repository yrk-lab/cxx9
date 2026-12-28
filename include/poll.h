/*
 * POSIX poll.h: poll is select's (sys/select.h), so only sockets
 * and standard input are ever ready.
 */
#ifndef __CXX_POLL_H
#define __CXX_POLL_H
#include <sys/select.h>

#define POLLIN		0x001
#define POLLPRI		0x002
#define POLLOUT		0x004
#define POLLERR		0x008
#define POLLHUP		0x010
#define POLLNVAL	0x020
#define POLLRDNORM	POLLIN
#define POLLWRNORM	POLLOUT

typedef unsigned long nfds_t;

struct pollfd {
	int	fd;
	short	events;
	short	revents;
};

#ifdef __cplusplus
inline int
#else
static int
#endif
poll(struct pollfd *p, nfds_t n, int ms)
{
	fd_set r, w;
	nfds_t i;
	int max, k;

	FD_ZERO(&r);
	FD_ZERO(&w);
	max = 0;
	for(i = 0; i < n; i++){
		if(p[i].fd < 0 || p[i].fd >= FD_SETSIZE)
			continue;
		if(p[i].events & POLLIN)
			FD_SET(p[i].fd, &r);
		if(p[i].events & POLLOUT)
			FD_SET(p[i].fd, &w);
		if(p[i].fd >= max)
			max = p[i].fd+1;
	}
	if(__cxx_select(max, &r, &w, 0, ms < 0 ? -1 : ms*1000LL) < 0)
		return -1;
	k = 0;
	for(i = 0; i < n; i++){
		p[i].revents = 0;
		if(p[i].fd < 0 || p[i].fd >= FD_SETSIZE)
			continue;
		if(FD_ISSET(p[i].fd, &r))
			p[i].revents |= POLLIN;
		if(FD_ISSET(p[i].fd, &w))
			p[i].revents |= POLLOUT;
		if(p[i].revents)
			k++;
	}
	return k;
}

#endif
