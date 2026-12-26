/*
 * The entry point of a C++ program that is a libthread program
 * (libthread.c), as main.c's is of others: libthread's main
 * calls threadmain, on a stack of mainstacksize in shared memory.
 */
#include <u.h>
#include <libc.h>
#include <thread.h>
#include "cxx.h"

extern void	_Z12__call_ctorsv(void);
extern int	__cxxmain(int, char**);
extern void	exit(int);
extern Libthread	_cxxlibthread;

Libthread	*_cxxlt = &_cxxlibthread;
int	mainstacksize = 16*1024*1024;

static int	argc;
static char	**argv;

static void
cxxmain(void*)
{
	_Z12__call_ctorsv();
	exit(__cxxmain(argc, argv));
}

void
threadmain(int ac, char *av[])
{
	argc = ac;
	argv = av;
	argv0 = av[0];
	setfcr(getfcr() & ~(FPINVAL|FPZDIV|FPOVFL|FPUNFL|FPINEX));
	__cxx_runmain(cxxmain, nil);
}
