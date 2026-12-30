/*
 * The entry point.  libc's _main calls main; the C++ main is
 * renamed __cxxmain in the generated C (edg/patch), so the static
 * constructors run first and main's value becomes the exit status.
 * It runs as the program's first thread, on a stack in shared
 * memory (rt/thread.c, rt/proc.c).
 */
#include <u.h>
#include <libc.h>
#include "cxx.h"

/* EDG's __call_ctors (static_init.c) has C++ linkage */
extern void	_Z12__call_ctorsv(void);
extern int	__cxxmain(int, char**);
extern void	exit(int);
extern void	__cxx_envsetup(void);	/* rt/env.c */

Libthread	*_cxxlt;		/* not libthread's: threadmain.c */

static int	argc;
static char	**argv;

static void
cxxmain(void*)
{
	__cxx_envsetup();
	_Z12__call_ctorsv();
	exit(__cxxmain(argc, argv));
}

void
main(int ac, char *av[])
{
	argc = ac;
	argv = av;
	/*
	 * IEEE default, which C and C++ assume: an invalid operation, a
	 * division by zero or an overflow gives a NaN or an infinity and
	 * goes on; Plan 9 starts a program with them trapping.  Threads
	 * take main's setting (proc.c).
	 */
	setfcr(getfcr() & ~(FPINVAL|FPZDIV|FPOVFL|FPUNFL|FPINEX));
	__cxx_runmain(cxxmain, nil);
}
