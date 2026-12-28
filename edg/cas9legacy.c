/*
 * atomic.c's compare and swap on the 4th edition: libc's cas32 and
 * cas64, which libc.h does not declare.  A read of 32 bits is one
 * already; one of 64 may be two, so a compare and swap that changes
 * nothing makes sure.
 */
#include <u.h>
#include <libc.h>

extern int	cas32(u32int*, u32int, u32int);
extern int	cas64(u64int*, u64int, u64int);

int
__cxx_cas32(u32int *p, u32int o, u32int n)
{
	return cas32(p, o, n);
}

int
__cxx_cas64(u64int *p, u64int o, u64int n)
{
	return cas64(p, o, n);
}

u32int
__cxx_get32(u32int *p)
{
	return *(volatile u32int*)p;
}

u64int
__cxx_get64(u64int *p)
{
	u64int o;

	do
		o = *(volatile u64int*)p;
	while(!cas64(p, o, o));
	return o;
}
