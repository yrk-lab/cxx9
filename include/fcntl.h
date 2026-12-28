/*
 * POSIX fcntl.h (rt/posix.c).  O_RDONLY, O_WRONLY and O_RDWR are
 * Plan 9's OREAD, OWRITE and ORDWR; the other flags are POSIX's.
 * The native open has Plan 9's flags: this one is __cxx_open,
 * named by an inline function rather than a macro, which would
 * rename fstream's open member as well.
 */
#ifndef __CXX_FCNTL_H
#define __CXX_FCNTL_H
#include <sys/types.h>

#define O_RDONLY	0
#define O_WRONLY	1
#define O_RDWR	2
#define O_ACCMODE	3
#define O_CREAT	0100
#define O_EXCL	0200
#define O_NOCTTY	0400
#define O_TRUNC	01000
#define O_APPEND	02000
#define O_NONBLOCK	04000
#define O_DIRECTORY	0200000
#define O_NOFOLLOW	0400000
#define O_CLOEXEC	02000000

/* openat and unlinkat; there is no AT_SYMLINK_NOFOLLOW */
#define AT_FDCWD	(-100)
#define AT_REMOVEDIR	0x200

/*
 * fcntl (rt/net.c) knows a socket's O_NONBLOCK; a file has no flags
 * and close-on-exec is fixed when it is opened.  F_DUPFD_CLOEXEC is
 * F_DUPFD.
 */
#define F_DUPFD	0
#define F_DUPFD_CLOEXEC	1030
#define F_GETFD	1
#define F_SETFD	2
#define F_GETFL	3
#define F_SETFL	4
#define FD_CLOEXEC	1

/*
 * Plan 9 has no record locks: a lock on any range of a file, read or
 * write, locks all of it against other programs, by holding the
 * exclusive-use file L.name beside it open (rt/flock.c)
 */
#define F_GETLK	5
#define F_SETLK	6
#define F_SETLKW	7
#define F_RDLCK	0
#define F_WRLCK	1
#define F_UNLCK	2

struct flock {
	short	l_type;
	short	l_whence;
	off_t	l_start;
	off_t	l_len;
	pid_t	l_pid;
};

/* not libc's: goken's Linux-hosted one has an openat */
#define openat	__cxx_openat

#ifdef __cplusplus
extern "C" {
#endif
int	__cxx_open(const char*, int, mode_t);
int	openat(int, const char*, int, ...);
int	fcntl(int, int, ...);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
inline int
open(const char *name, int flags, mode_t mode = 0)
{
	return __cxx_open(name, flags, mode);
}
#else
/* C: the mode is optional too */
#define __cxx_open3(name, flags, mode, ...)	__cxx_open(name, flags, mode)
#define open(...)	__cxx_open3(__VA_ARGS__, 0, 0)
#endif

#endif
