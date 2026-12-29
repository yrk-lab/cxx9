/*
 * include/sys/mman.h: mappings are page-aligned heap blocks, listed
 * so that munmap can free them.  MAP_FIXED within one of them zeroes
 * or reads in place.  Shared memory's fds (shm_open) map their block
 * in rt/shm.c's segment.  Pages asked for with PROT_EXEC are made
 * runnable with segflush, and stay writable (for JIT compilers).
 * Zeroed pages go back to the system with segfree, so that a big
 * mapping takes memory only where it is used.
 */
#include <u.h>
#include <libc.h>

typedef struct Map Map;

struct Map
{
	uchar	*base;
	uvlong	len;
	Map	*next;
};

enum
{
	Pagesize	= 4096,
	Protwrite	= 2,
	Protexec	= 4,
	Mapshared	= 0x01,
	Mapfixed	= 0x10,
	Mapanon		= 0x20,
	Madvdontneed	= 4,
	Madvfree	= 8,
	Tablemem	= 1<<20,	/* the kernel's page tables map this much */
	EBADF		= 9,
	ENOMEM		= 12,
	EINVAL		= 22,
	ENODEV		= 19,
};

extern int	*__errno(void);
extern int	__cxx_isshm(int);
extern void	*__cxx_shmmap(int, uvlong);
extern int	__cxx_shmunmap(void*);

static Lock maplk;
static Map *maps;

static void*
fail(int e)
{
	*__errno() = e;
	return (void*)-1;
}

/*
 * The whole pages come back from the system as zeros when touched.
 * 9front's segfree frees pages past the end of a range that has a
 * page table never used, so each table gets a page first.
 */
static void
zero(uchar *p, uvlong len)
{
	uchar *a, *e, *q;

	a = (uchar*)(((uintptr)p + Pagesize-1) & ~(uintptr)(Pagesize-1));
	e = (uchar*)((uintptr)(p + len) & ~(uintptr)(Pagesize-1));
	if(a < e){
		for(q = a; q < e; q += Tablemem/2)
			*q = 0;
		e[-1] = 0;
	}
	if(a >= e || segfree(a, e - a) < 0){
		memset(p, 0, len);
		return;
	}
	memset(p, 0, a - p);
	memset(e, 0, p + len - e);
}

static int
fill(uchar *p, uvlong len, int fd, vlong off)
{
	long n;

	zero(p, len);
	while(fd >= 0 && len > 0){
		n = pread(fd, p, len > 1<<30 ? 1<<30 : len, off);
		if(n < 0)
			return -1;
		if(n == 0)
			break;
		p += n;
		off += n;
		len -= n;
	}
	return 0;
}

void*
mmap(void *addr, uvlong len, int prot, int flags, int fd, vlong off)
{
	uchar *p;
	Map *m;

	if(len == 0)
		return fail(EINVAL);
	if((flags & Mapanon) != 0)
		fd = -1;
	else if(fd < 0)
		return fail(EBADF);
	else if(__cxx_isshm(fd))
		return (p = __cxx_shmmap(fd, len)) != nil ? p : (void*)-1;
	else if((flags & Mapshared) != 0 && (prot & Protwrite) != 0)
		return fail(ENODEV);
	if((flags & Mapfixed) != 0){
		lock(&maplk);
		for(m = maps; m != nil; m = m->next)
			if((uchar*)addr >= m->base && (uchar*)addr+len <= m->base+m->len)
				break;
		unlock(&maplk);
		if(m == nil)
			return fail(EINVAL);
		if(fill(addr, len, fd, off) < 0)
			return fail(EBADF);
		if((prot & Protexec) != 0)
			segflush(addr, len);
		return addr;
	}
	len = (len + Pagesize-1) & ~(uvlong)(Pagesize-1);
	if(len > 0xFFFFFFFFULL - Pagesize)
		return fail(ENOMEM);
	m = malloc(sizeof *m);
	p = mallocalign(len, Pagesize, 0, 0);
	if(m == nil || p == nil){
		free(m);
		free(p);
		return fail(ENOMEM);
	}
	if(fill(p, len, fd, off) < 0){
		free(m);
		free(p);
		return fail(EBADF);
	}
	if((prot & Protexec) != 0)
		segflush(p, len);
	m->base = p;
	m->len = len;
	lock(&maplk);
	m->next = maps;
	maps = m;
	unlock(&maplk);
	return p;
}

int
munmap(void *addr, uvlong len)
{
	Map *m, **l;

	if(__cxx_shmunmap(addr))
		return 0;
	lock(&maplk);
	for(l = &maps; (m = *l) != nil; l = &m->next)
		if(m->base == addr && len >= m->len){
			*l = m->next;
			break;
		}
	unlock(&maplk);
	if(m != nil){
		free(m->base);
		free(m);
	}
	return 0;
}

int
mprotect(void *addr, uvlong len, int prot)
{
	if((prot & Protexec) != 0)
		segflush(addr, len);
	return 0;
}

int
madvise(void *addr, uvlong len, int advice)
{
	if(advice == Madvdontneed || advice == Madvfree)
		zero(addr, len);
	return 0;
}

int
msync(void*, uvlong, int)
{
	return 0;
}

int
mlock(void*, uvlong)
{
	return 0;
}

int
munlock(void*, uvlong)
{
	return 0;
}
