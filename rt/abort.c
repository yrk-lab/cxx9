/*
 * abort, for std::terminate among others: libc's stops only the process
 * that calls it, and the program's other threads would wait for it.
 */
#include <u.h>
#define abort	libcabort	/* 9front's is _Noreturn, 9legacy's not */
#include <libc.h>
#undef abort

extern void	__cxx_killkin(void);

void
abort(void)
{
	__cxx_killkin();
	while(*(volatile int*)0)
		;
}
