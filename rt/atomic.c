/*
 * The atomic operations that EDG's C calls for the GCC and clang
 * builtins, as libatomic has them: __atomic_*_N on 1, 2, 4 or 8
 * bytes, the generic ones on objects of any size (their size first),
 * and the fences.  The Plan 9 compilers have none: each
 * operation is done under one lock, whose taking and letting go are
 * full barriers on the processors Plan 9 runs on.  The memory orders
 * are therefore all seq_cst.  The functions for each size are made by
 * macros that paste names (##), which need cpp: compile with -p.
 */
#include <u.h>
#include <libc.h>

static Lock	atomlk;

#define	ATOMIC(N, T) \
T \
__atomic_load_##N(void *p, int) \
{ \
	T v; \
\
	lock(&atomlk); \
	v = *(T*)p; \
	unlock(&atomlk); \
	return v; \
} \
\
void \
__atomic_store_##N(void *p, T v, int) \
{ \
	lock(&atomlk); \
	*(T*)p = v; \
	unlock(&atomlk); \
} \
\
T \
__atomic_exchange_##N(void *p, T v, int) \
{ \
	T o; \
\
	lock(&atomlk); \
	o = *(T*)p; \
	*(T*)p = v; \
	unlock(&atomlk); \
	return o; \
} \
\
int \
__atomic_compare_exchange_##N(void *p, void *e, T v, int, int) \
{ \
	int r; \
\
	lock(&atomlk); \
	r = *(T*)p == *(T*)e; \
	if(r) \
		*(T*)p = v; \
	else \
		*(T*)e = *(T*)p; \
	unlock(&atomlk); \
	return r; \
} \
\
OP(N, T, add, o + v) \
OP(N, T, sub, o - v) \
OP(N, T, and, o & v) \
OP(N, T, or, o | v) \
OP(N, T, xor, o ^ v) \
OP(N, T, nand, ~(o & v))

/* __atomic_fetch_op_N gives the old value, __atomic_op_fetch_N the new */
#define	OP(N, T, op, e) \
T \
__atomic_fetch_##op##_##N(void *p, T v, int) \
{ \
	T o; \
\
	lock(&atomlk); \
	o = *(T*)p; \
	*(T*)p = e; \
	unlock(&atomlk); \
	return o; \
} \
\
T \
__atomic_##op##_fetch_##N(void *p, T v, int) \
{ \
	T o, n; \
\
	lock(&atomlk); \
	o = *(T*)p; \
	n = e; \
	*(T*)p = n; \
	unlock(&atomlk); \
	return n; \
}

ATOMIC(1, uchar)
ATOMIC(2, ushort)
ATOMIC(4, u32int)
ATOMIC(8, u64int)

void
__atomic_load(usize n, void *p, void *r, int)
{
	lock(&atomlk);
	memmove(r, p, n);
	unlock(&atomlk);
}

void
__atomic_store(usize n, void *p, void *v, int)
{
	lock(&atomlk);
	memmove(p, v, n);
	unlock(&atomlk);
}

void
__atomic_exchange(usize n, void *p, void *v, void *r, int)
{
	uchar t[64], *o;

	o = t;
	if(n > sizeof t && (o = malloc(n)) == nil)
		abort();
	lock(&atomlk);
	memmove(o, p, n);
	memmove(p, v, n);
	unlock(&atomlk);
	memmove(r, o, n);
	if(o != t)
		free(o);
}

int
__atomic_compare_exchange(usize n, void *p, void *e, void *d, int, int)
{
	int r;

	lock(&atomlk);
	r = memcmp(p, e, n) == 0;
	if(r)
		memmove(p, d, n);
	else
		memmove(e, p, n);
	unlock(&atomlk);
	return r;
}

void
__atomic_thread_fence(int)
{
	lock(&atomlk);
	unlock(&atomlk);
}

void
__atomic_signal_fence(int)
{
}
