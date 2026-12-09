/*
 * The entry point.  libc's _main calls main; the C++ main is
 * renamed __cxxmain in the generated C (edg/patch), so the static
 * constructors run first and main's value becomes the exit status.
 */
#include <u.h>
#include <libc.h>

/* EDG's __call_ctors (static_init.c) has C++ linkage */
extern void	_Z12__call_ctorsv(void);
extern int	__cxxmain(int, char**);
extern void	exit(int);

void
main(int argc, char *argv[])
{
	_Z12__call_ctorsv();
	exit(__cxxmain(argc, argv));
}
