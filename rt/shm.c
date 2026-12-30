/*
 * POSIX shared memory (shm_open; mmap, ftruncate, close and dup of its
 * fds) in one global segment (#g) that a program and the programs it
 * starts attach at the same address.  The segment's name, cxx9.pid, is
 * chosen in $cxx9shm when the first program of the family starts,
 * before it starts any other (rt/env.c), as each program has a copy of
 * its parent's environment; the first process that needs the segment
 * makes it, and the others attach it.  Blocks are page-rounded, with a
 * header page, counted by the fds, mappings and messages in flight that
 * hold them; the last one frees the block.  A block's offset is what
 * sendmsg sends for its fd (rt/net.c).  A program that execs keeps the
 * segment.
 *
 * shm_open makes a new block whatever the name: a name is never shared
 * (WebKit unlinks it at once), and shm_unlink does nothing.  The pages
 * of freed blocks stay with the segment.  Its name is removed with the
 * maker's last file of it, also when the maker is killed; the segment
 * goes when the last process detaches.
 */
#include <u.h>
#include <libc.h>
#include <tos.h>

enum
{
	Maxarena	= 16ULL<<30,
	Page		= 4096,
	Magic		= 0x6d687363,	/* "cshm" */
	Nfd		= 1024,		/* as rt/net.c's sockets */
	Ocreat		= 0100,
	Ebadf		= 9,
	Enomem		= 12,
	Einval		= 22,
	Enospc		= 28,
};

typedef struct Arena Arena;
typedef struct Blk Blk;

struct Arena
{
	Lock	lk;
	uvlong	top;	/* offset of the space never used */
	uvlong	free;	/* offset of the first free block, by address */
};

struct Blk
{
	u32int	magic;
	int	ref;
	uvlong	len;	/* with this page */
	uvlong	next;	/* the next free block */
};

extern int	*__errno(void);
extern int	(*__cxx_faulted)(char*);	/* rt/signal.c */

static Arena	*arena;
static uvlong	arenava, arenalen;	/* setspace */
static char	segname[32];
static Lock	shmlock;
static uvlong	shmoff[Nfd];	/* an fd's block, 0 before ftruncate */
static char	isshm[Nfd];

static int
seterrno(int e)
{
	*__errno() = e;
	return -1;
}

/*
 * Where the segment goes, the same in every program: far above the heap
 * and below the stack, by the size of the user's address space, which is
 * 2^47 bytes on amd64 and 2^35 on arm64.
 */
static void
setspace(void)
{
	uvlong top;

	for(top = 1ULL<<32; top < (uintptr)_tos; top <<= 1)
		;
	arenava = top/8*5;
	arenalen = top/4;
	if(arenalen > Maxarena)
		arenalen = Maxarena;
}

/* the segment is already here: a program started by exec keeps it */
static int
haveseg(void)
{
	char buf[2048], *f[8], *l, *e;
	int fd, n, i;

	snprint(buf, sizeof buf, "/proc/%d/segment", getpid());
	if((fd = open(buf, OREAD)) < 0)
		return 0;
	n = readn(fd, buf, sizeof buf - 1);
	close(fd);
	if(n <= 0)
		return 0;
	buf[n] = 0;
	for(l = buf; (e = strchr(l, '\n')) != nil; l = e + 1){
		*e = 0;
		/* name, R if read-only, base, top, ref */
		n = tokenize(l, f, nelem(f));
		for(i = 1; i < n; i++)
			if(strtoull(f[i], nil, 16) == arenava)
				return 1;
	}
	return 0;
}

/*
 * A process of the program that started before the segment was
 * attached hasn't got it (threads are processes): its first touch
 * faults, and it attaches the segment and goes on.
 */
static int
faulted(char *note)
{
	char *p;
	uvlong a;

	if(strncmp(note, "sys: trap: fault ", 17) != 0 || (p = strstr(note, "addr=")) == nil)
		return 0;
	a = strtoull(p + 5, nil, 0);
	if(arena == nil || a < arenava || a >= arenava + arenalen || haveseg())
		return 0;
	return segattach(0, segname, nil, 0) != (void*)-1;
}

/* the name of the family's segment, chosen before any child starts */
void
__cxx_shmname(void)
{
	char buf[32];

	if(access("/env/cxx9shm", AEXIST) == 0)
		return;
	snprint(buf, sizeof buf, "cxx9.%d", getpid());
	putenv("cxx9shm", buf);
}

/* attaches the family's segment, if it is there */
static void*
join(void)
{
	void *va;

	va = segattach(0, segname, nil, 0);
	if(va == (void*)-1 && haveseg())
		va = (void*)arenava;
	return va != (void*)-1 ? va : nil;
}

/*
 * makes the family's segment, open while this program runs, so that its
 * name goes with the program; nil if another process was first
 */
static void*
make(void)
{
	static int keep = -1;
	char buf[64];
	void *va;
	int fd;

	snprint(buf, sizeof buf, "#g/%s", segname);
	if((keep = create(buf, OREAD|ORCLOSE, DMDIR|0700)) < 0)
		return nil;
	snprint(buf, sizeof buf, "#g/%s/ctl", segname);
	if((fd = open(buf, OWRITE)) < 0)
		goto gone;
	if(fprint(fd, "va %#llux %#llux", arenava, arenalen) < 0){
		close(fd);
		goto gone;
	}
	close(fd);
	if((va = segattach(0, segname, nil, 0)) == (void*)-1)
		goto gone;
	((Arena*)va)->top = Page;
	return va;

gone:
	close(keep);
	keep = -1;
	return nil;
}

/* attaches the family's segment, making it if there is none */
static int
attach(void)
{
	char *name;
	void *va;
	int i;

	lock(&shmlock);
	if(arena != nil){
		unlock(&shmlock);
		return 0;
	}
	setspace();
	if((name = getenv("cxx9shm")) == nil){
		unlock(&shmlock);
		return -1;
	}
	snprint(segname, sizeof segname, "%s", name);
	free(name);

	/* another process may be making it: wait until it is ready */
	va = nil;
	for(i = 0; i < 100 && va == nil; i++){
		if((va = join()) == nil && (va = make()) == nil)
			sleep(10);
		else if(((Arena*)va)->top == 0){
			sleep(10);
			if(((Arena*)va)->top == 0)
				va = nil;
		}
	}
	if(va == nil){
		unlock(&shmlock);
		return -1;
	}
	arena = va;
	__cxx_faulted = faulted;
	unlock(&shmlock);
	return 0;
}

static Blk*
blk(uvlong off)
{
	return (Blk*)((uchar*)arena + off);
}

/* a block of at least len bytes after its header page; 0 if none */
static uvlong
balloc(uvlong len)
{
	uvlong off, *prev, rest;
	Blk *b, *r;

	len = (len + 2*Page - 1) & ~(uvlong)(Page - 1);
	lock(&arena->lk);
	for(prev = &arena->free; (off = *prev) != 0; prev = &b->next){
		b = blk(off);
		if(b->len < len)
			continue;
		rest = b->len - len;
		if(rest >= 2*Page){	/* split off the rest, still free */
			r = blk(off + len);
			r->magic = Magic;
			r->ref = 0;
			r->len = rest;
			r->next = b->next;
			*prev = off + len;
			b->len = len;
		}else
			*prev = b->next;
		goto found;
	}
	if(arena->top + len > arenalen){
		unlock(&arena->lk);
		return 0;
	}
	off = arena->top;
	arena->top += len;
	b = blk(off);
	b->len = len;
found:
	b->magic = Magic;
	b->ref = 1;
	b->next = 0;
	unlock(&arena->lk);
	return off;
}

/* back on the free list in address order, joined with its neighbours */
static void
bfree(uvlong off)
{
	uvlong *prev, n;
	Blk *b, *p;

	b = blk(off);
	p = nil;
	for(prev = &arena->free; (n = *prev) != 0 && n < off; prev = &blk(n)->next)
		p = blk(n);
	b->next = n;
	*prev = off;
	if(n != 0 && off + b->len == n){
		b->len += blk(n)->len;
		b->next = blk(n)->next;
	}
	if(p != nil && (uchar*)p + p->len == (uchar*)b){
		p->len += b->len;
		p->next = b->next;
	}
}

void
__cxx_shmref(uvlong off)
{
	Blk *b;

	b = blk(off);
	lock(&arena->lk);
	b->ref++;
	unlock(&arena->lk);
}

static void
shmput(uvlong off)
{
	Blk *b;

	b = blk(off);
	lock(&arena->lk);
	if(--b->ref == 0)
		bfree(off);
	unlock(&arena->lk);
}

static int
newfd(uvlong off)
{
	int fd;

	if((fd = open("/dev/null", OREAD)) < 0)
		return seterrno(Enomem);
	if(fd >= Nfd){
		close(fd);
		return seterrno(Enomem);
	}
	lock(&shmlock);
	isshm[fd] = 1;
	shmoff[fd] = off;
	unlock(&shmlock);
	return fd;
}

int
shm_open(const char*, int flags, uint)
{
	if((flags & Ocreat) == 0)
		return seterrno(Einval);
	if(attach() < 0)
		return seterrno(Enospc);
	return newfd(0);
}

int
shm_unlink(const char*)
{
	return 0;
}

/* 1 if fd is shared memory */
int
__cxx_isshm(int fd)
{
	return fd >= 0 && fd < Nfd && isshm[fd];
}

/* fd's block, holding it for a message; 0 if it has none */
uvlong
__cxx_shmsend(int fd)
{
	uvlong off;

	if(!__cxx_isshm(fd) || (off = shmoff[fd]) == 0)
		return 0;
	__cxx_shmref(off);
	return off;
}

/* an fd for a block a message brought, and held */
int
__cxx_shmrecv(uvlong off)
{
	if(attach() < 0 || off < Page || off >= arenalen || blk(off)->magic != Magic)
		return seterrno(Einval);
	return newfd(off);
}

int
__cxx_shmclose(int fd)
{
	uvlong off;

	lock(&shmlock);
	off = shmoff[fd];
	isshm[fd] = 0;
	shmoff[fd] = 0;
	unlock(&shmlock);
	if(off != 0)
		shmput(off);
	return close(fd);
}

int
__cxx_shmdup(int fd, int nfd)
{
	if(nfd < 0 || nfd >= Nfd){
		close(nfd);
		return seterrno(Enomem);
	}
	lock(&shmlock);
	isshm[nfd] = 1;
	if((shmoff[nfd] = shmoff[fd]) != 0)
		__cxx_shmref(shmoff[nfd]);
	unlock(&shmlock);
	return nfd;
}

int
__cxx_shmtruncate(int fd, vlong len)
{
	uvlong off;

	if(len < 0)
		return seterrno(Einval);
	if((off = shmoff[fd]) != 0)
		return (uvlong)len <= blk(off)->len - Page ? 0 : seterrno(Einval);
	if((off = balloc(len)) == 0)
		return seterrno(Enomem);
	lock(&shmlock);
	shmoff[fd] = off;
	unlock(&shmlock);
	return 0;
}

/* where fd's block is, holding it for the mapping */
void*
__cxx_shmmap(int fd, uvlong len)
{
	uvlong off;

	if((off = shmoff[fd]) == 0 || len > blk(off)->len - Page){
		seterrno(Einval);
		return nil;
	}
	__cxx_shmref(off);
	return (uchar*)blk(off) + Page;
}

/* 1 if p is a mapping of a block, which it lets go of */
int
__cxx_shmunmap(void *p)
{
	uchar *a;

	a = p;
	if(arena == nil || a < (uchar*)arena + 2*Page || a >= (uchar*)arena + arenalen)
		return 0;
	shmput(a - Page - (uchar*)arena);
	return 1;
}
