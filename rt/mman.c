/*
 * include/sys/mman.h: mappings are page-aligned heap blocks, listed
 * so that munmap can free them.  MAP_FIXED within one of them zeroes
 * or reads in place.  Shared memory's fds (shm_open) map their block
 * in rt/shm.c's segment.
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
	Mapshared	= 0x01,
	Mapfixed	= 0x10,
	Mapanon		= 0x20,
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

static int
fill(uchar *p, uvlong len, int fd, vlong off)
{
	long n;

	memset(p, 0, len);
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
mprotect(void*, uvlong, int)
{
	return 0;
}

int
madvise(void*, uvlong, int)
{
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
