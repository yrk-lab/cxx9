/* POSIX sys/un.h: Unix domain addresses; only socket pairs work (rt/net.c) */
#ifndef __CXX_SYS_UN_H
#define __CXX_SYS_UN_H
#include <sys/socket.h>

struct sockaddr_un {
	sa_family_t	sun_family;
	char	sun_path[108];
};
#endif
