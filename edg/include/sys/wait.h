/*
 * POSIX sys/wait.h (rt/wait.c), statuses as glibc encodes them.  libc
 * has wait and waitpid with other types; these are __cxx_wait and
 * __cxx_waitpid.
 */
#ifndef __CXX_SYS_WAIT_H
#define __CXX_SYS_WAIT_H
#include <sys/types.h>

#define WNOHANG	1
#define WUNTRACED	2
#define WEXITSTATUS(s)	(((s) >> 8) & 0xff)
#define WTERMSIG(s)	((s) & 0x7f)
#define WSTOPSIG(s)	WEXITSTATUS(s)
#define WIFEXITED(s)	(WTERMSIG(s) == 0)
#define WIFSIGNALED(s)	(WTERMSIG(s) != 0 && WTERMSIG(s) != 0x7f)
#define WIFSTOPPED(s)	(((s) & 0xff) == 0x7f)
#define WCOREDUMP(s)	((s) & 0x80)

#ifdef __cplusplus
extern "C" {
#endif
#define wait	__cxx_wait
#define waitpid	__cxx_waitpid
pid_t	wait(int*);
pid_t	waitpid(pid_t, int*, int);
#ifdef __cplusplus
}
#endif

#endif
