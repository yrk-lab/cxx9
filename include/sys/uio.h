/* POSIX sys/uio.h: struct iovec, for sendmsg and recvmsg (rt/net.c) */
#ifndef __CXX_SYS_UIO_H
#define __CXX_SYS_UIO_H
#include <sys/types.h>

struct iovec {
	void	*iov_base;
	size_t	iov_len;
};
#endif
