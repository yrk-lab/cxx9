/*
 * POSIX poll.h: poll (rt/net.c) waits for sockets, pipes, terminals and
 * other files whose reads wait; a file with a length is always ready.
 */
#ifndef __CXX_POLL_H
#define __CXX_POLL_H
#include <sys/types.h>
#ifndef __cplusplus
#define close	closesocket	/* as sys/socket.h's: it ends what poll starts */
#endif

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
extern "C"
#endif
int	poll(struct pollfd*, nfds_t, int);

#endif
