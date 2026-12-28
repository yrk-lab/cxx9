/* POSIX pwd.h: only the user who runs the program (rt/unix.c) */
#ifndef __CXX_PWD_H
#define __CXX_PWD_H
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif
struct passwd {
	char	*pw_name;
	char	*pw_passwd;
	uid_t	pw_uid;
	gid_t	pw_gid;
	char	*pw_gecos;
	char	*pw_dir;
	char	*pw_shell;
};

struct passwd	*getpwuid(uid_t);
#ifdef __cplusplus
}
#endif

#endif
