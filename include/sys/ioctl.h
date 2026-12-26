/* sys/ioctl.h: a socket's bytes to read, and whether it blocks (rt/net.c) */
#ifndef __CXX_SYS_IOCTL_H
#define __CXX_SYS_IOCTL_H

#define FIONREAD	0x541B
#define FIONBIO	0x5421

#ifdef __cplusplus
extern "C"
#endif
int	ioctl(int, unsigned long, ...);

#endif
