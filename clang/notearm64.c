/*
 * notify for arm64.  7c's code finds its data from R28, which nothing
 * else changes, so the kernel leaves it alone when it calls a note
 * handler.  Code that follows ARM's own convention, as a JIT's does, may
 * have anything there when the note comes: set R28 before the handler
 * runs.  This is the program's notify, for libc's atnotify and for
 * libthread, because it is linked before libc's.
 */
#include <u.h>
#include <libc.h>

void	(*__cxx_notef)(void*, char*);

__asm__(
	".text\n"
	".globl notify\n"
	".globl __cxx_noteentry\n"
"notify:\n"
	"	adr x9, __cxx_notef\n"
	"	str x0, [x9]\n"
	"	cbz x0, 1f\n"
	"	adr x0, __cxx_noteentry\n"
"1:	str x0, [sp, #8]\n"		/* the argument's slot */
	"	mov x0, #28\n"		/* NOTIFY in libc's 9syscall/sys.h */
	"	svc #0\n"
	"	ret\n"
	/* the arguments, in R0 and on the stack, are the handler's */
"__cxx_noteentry:\n"
	"	adr x28, setSB\n"
	"	adr x9, __cxx_notef\n"
	"	ldr x9, [x9]\n"
	"	br x9\n"
);
