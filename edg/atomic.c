/*
 * The atomic operations that EDG's and llvm-cbe's C calls for the GCC
 * and clang builtins, as libatomic has them: __atomic_*_N on 1, 2, 4 or
 * 8 bytes, the generic ones on objects of any size (their size first),
 * and the fences.
 *
 * All are made of the system's compare and swap (cas9front.c,
 * cas9legacy.c), which is a full barrier, so the memory orders are
 * all seq_cst.  A byte or two are changed by a compare and swap of the
 * word they are in.  The generic ones are under a lock: the compilers
 * call them only for objects that no _N fits.  The functions for each
 * size are made by macros that paste names (##), which need cpp: compile
 * with -p.
 */
#include <u.h>
#include <libc.h>

extern int	__cxx_cas32(u32int*, u32int, u32int);
extern int	__cxx_cas64(u64int*, u64int, u64int);
extern u32int	__cxx_get32(u32int*);
extern u64int	__cxx_get64(u64int*);

static Lock	atomlk;
static u32int	fence;

#define	get_4	__cxx_get32
#define	get_8	__cxx_get64
#define	cas_4	__cxx_cas32
#define	cas_8	__cxx_cas64

/* the word that p is in, and how far up it p's bytes are */
#define	WORD(p)	((u32int*)((uintptr)(p) & ~(uintptr)3))
#define	SHIFT(p)	(((uintptr)(p) & 3)*8)

static uchar
get_1(uchar *p)
{
	return get_4(WORD(p)) >> SHIFT(p);
}

static ushort
get_2(ushort *p)
{
	return get_4(WORD(p)) >> SHIFT(p);
}

/* o to n, in the bytes of *w that mask covers */
static int
casin(u32int *w, u32int mask, u32int o, u32int n)
{
	u32int v;

	do{
		v = get_4(w);
		if((v & mask) != o)
			return 0;
	}while(!cas_4(w, v, v & ~mask | n));
	return 1;
}

static int
cas_1(uchar *p, uchar o, uchar n)
{
	int s;

	s = SHIFT(p);
	return casin(WORD(p), (u32int)0xFF<<s, (u32int)o<<s, (u32int)n<<s);
}

static int
cas_2(ushort *p, ushort o, ushort n)
{
	int s;

	s = SHIFT(p);
	return casin(WORD(p), (u32int)0xFFFF<<s, (u32int)o<<s, (u32int)n<<s);
}

#define	ATOMIC(N, T) \
T \
__atomic_load_##N(void *p, int) \
{ \
	return get_##N(p); \
} \
\
T \
__atomic_exchange_##N(void *p, T v, int) \
{ \
	T o; \
\
	do \
		o = get_##N(p); \
	while(!cas_##N(p, o, v)); \
	return o; \
} \
\
void \
__atomic_store_##N(void *p, T v, int) \
{ \
	__atomic_exchange_##N(p, v, 0); \
} \
\
int \
__atomic_compare_exchange_##N(void *p, void *e, T v, int, int) \
{ \
	T o; \
\
	while(!cas_##N(p, *(T*)e, v)){ \
		o = get_##N(p); \
		if(o != *(T*)e){ \
			*(T*)e = o; \
			return 0; \
		} \
	} \
	return 1; \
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
	do \
		o = get_##N(p); \
	while(!cas_##N(p, o, e)); \
	return o; \
} \
\
T \
__atomic_##op##_fetch_##N(void *p, T v, int) \
{ \
	T o, n; \
\
	do{ \
		o = get_##N(p); \
		n = e; \
	}while(!cas_##N(p, o, n)); \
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
	cas_4(&fence, 0, 0);
}

void
__atomic_signal_fence(int)
{
}
