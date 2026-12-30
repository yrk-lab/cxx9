/*
 * POSIX unistd.h: what <filesystem> needs (rt/posix.c).  close and
 * access are the native ones (access's modes are POSIX's); the
 * native chdir leaves errno alone, so this one is __cxx_chdir.
 * Plan 9 has no links: link, symlink and readlink fail.
 */
#ifndef __CXX_UNISTD_H
#define __CXX_UNISTD_H
#include <sys/types.h>

#define _POSIX_VERSION	200809L
#define _POSIX_TIMERS	200809L	/* clock_gettime (rt/time.c) */
#define _POSIX_THREADS	200809L	/* pthread.h (rt/thread.c) */
#define STDIN_FILENO	0
#define STDOUT_FILENO	1
#define STDERR_FILENO	2
#define F_OK	0
#define X_OK	1
#define W_OK	2
#define R_OK	4
#define _PC_LINK_MAX	0
#define _PC_NAME_MAX	3
#define _PC_PATH_MAX	4
#define _SC_CLK_TCK	2	/* times counts milliseconds */
#define _SC_IOV_MAX	60
#define _SC_NPROCESSORS_ONLN	84
#define _SC_PAGE_SIZE	30
#define _SC_PAGESIZE	30
#define _SC_PHYS_PAGES	85

#define chdir	__cxx_chdir
#define sleep	__cxx_sleep
/* Plan 9 names it seek */
#define lseek	seek

#ifdef __cplusplus
extern "C" {
#endif
int	access(const char*, int);
long	sysconf(int);
extern char	**environ;	/* rt/env.c */
int	isatty(int);
int	close(int);
int	chdir(const char*);
char*	getcwd(char*, size_t);
int	rmdir(const char*);
int	unlink(const char*);
int	unlinkat(int, const char*, int);
int	link(const char*, const char*);
int	symlink(const char*, const char*);
ssize_t	readlink(const char*, char*, size_t);
int	truncate(const char*, off_t);
int	ftruncate(int, off_t);
long	pathconf(const char*, int);
int	getpid(void);
int	getppid(void);
unsigned int	sleep(unsigned int);
int	usleep(unsigned int);
int	pause(void);
int	gethostname(char*, size_t);
uid_t	geteuid(void);
gid_t	getgid(void);
gid_t	getegid(void);
int	getpagesize(void);
int	fsync(int);
int	fdatasync(int);
int	fchown(int, uid_t, gid_t);
/* the native ones (zlib) */
long	read(int, void*, long);
long	write(int, const void*, long);
long	pread(int, void*, long, long long);	/* libc's */
long	pwrite(int, const void*, long, long long);
int	pipe(int*);
int	__cxx_dup(int);
int	dup2(int, int);
int	fork(void);
int	setsid(void);
int	execv(const char*, char *const*);
int	execve(const char*, char *const*, char *const*);
int	execvp(const char*, char *const*);
void	_exit(int);
unsigned int	getuid(void);
off_t	seek(int, off_t, int);
#ifdef __cplusplus
}

/* libc's has two arguments */
inline int
dup(int fd)
{
	return __cxx_dup(fd);
}
#endif

#endif
