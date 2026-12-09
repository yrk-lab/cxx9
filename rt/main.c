/*
 * The entry point.  libc's _main calls main; the C++ main is
 * renamed __cxxmain in the generated C (edg/patch), so the static
 * constructors run first and main's value becomes the exit status.
 * It runs as the program's first thread, on a stack in shared
 * memory (rt/thread.c, rt/proc.c).
 */
#include <u.h>
#include <libc.h>

/* EDG's __call_ctors (static_init.c) has C++ linkage */
extern void	_Z12__call_ctorsv(void);
extern int	__cxxmain(int, char**);
extern void	exit(int);
extern void	__edg9_runmain(void (*)(void*), void*);

static int	argc;
static char	**argv;

static void
cxxmain(void*)
{
	_Z12__call_ctorsv();
	exit(__cxxmain(argc, argv));
}

void
main(int ac, char *av[])
{
	argc = ac;
	argv = av;
	__edg9_runmain(cxxmain, nil);
}
