/* atomic.c's compare and swap on 9front: atomic(2) */
#include <u.h>
#include <libc.h>

int
__cxx_cas32(u32int *p, u32int o, u32int n)
{
	return acasl((Along*)p, o, n);
}

int
__cxx_cas64(u64int *p, u64int o, u64int n)
{
	return acasv((Avlong*)p, o, n);
}

u32int
__cxx_get32(u32int *p)
{
	return agetl((Along*)p);
}

u64int
__cxx_get64(u64int *p)
{
	return agetv((Avlong*)p);
}
