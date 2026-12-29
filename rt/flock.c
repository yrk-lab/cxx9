/*
 * fcntl's record locks (F_SETLK, F_SETLKW, F_GETLK) for files: Plan
 * 9 has none, so a lock on any range of a file is a lock on all of
 * it, read or write, held by keeping L.name, an exclusive-use file
 * (DMEXCL) beside it, open.  The file server keeps the others out,
 * on this machine or another; where it can't, as u9fs, F_SETLK fails
 * with ENOLCK.  The locks are the program's, as POSIX's are the
 * process's: they are given up when every range is unlocked, or when
 * the program exits.
 */
#include <u.h>
#include <libc.h>

typedef struct Flock Flock;
typedef struct Held Held;
typedef struct Range Range;

/* include/fcntl.h */
struct Flock
{
	short	type;
	short	whence;
	vlong	start;
	vlong	len;
	int	pid;
};

enum
{
	Fgetlk	= 5,
	Fsetlk	= 6,
	Fsetlkw	= 7,
	Frdlck	= 0,
	Fwrlck	= 1,
	Funlck	= 2,

	Eagain	= 11,
	Einval	= 22,
	Enolck	= 37,
};

struct Range
{
	vlong	start;
	vlong	len;	/* 0: to the end */
	Range	*next;
};

/* a file this program holds a lock on */
struct Held
{
	ushort	type;
	uint	dev;
	uvlong	path;
	int	fd;	/* L.name's */
	Range	*ranges;
	Held	*next;
};

extern int	*__errno(void);

static Lock	heldlk;
static Held	*held;

static int
seterrno(int e)
{
	*__errno() = e;
	return -1;
}

static Held**
findheld(Dir *d)
{
	Held **h;

	for(h = &held; *h != nil; h = &(*h)->next)
		if((*h)->type == d->type && (*h)->dev == d->dev &&
		    (*h)->path == d->qid.path)
			return h;
	return h;
}

/* the name of fd's L. file, which the caller frees */
static char*
lockname(int fd)
{
	char buf[1024], *p;

	if(fd2path(fd, buf, sizeof buf) < 0)
		return nil;
	if((p = strrchr(buf, '/')) == nil)
		return smprint("L.%s", buf);
	*p++ = 0;
	return smprint("%s/L.%s", buf, p);
}

/*
 * fd, if its file server keeps it for exclusive use (u9fs and QEMU's
 * 9P don't): then a lock is a lock, else none is made
 */
static int
excl(int fd)
{
	Dir *d;
	int ok;

	if(fd < 0)
		return -1;
	ok = (d = dirfstat(fd)) != nil && (d->qid.type & QTEXCL) != 0;
	free(d);
	if(!ok){
		close(fd);
		return -1;
	}
	return fd;
}

/*
 * opens name for exclusive use, made if need be: the fd, or -1 with
 * *busy set if another has it open
 */
static int
openexcl(char *name, int *busy)
{
	int fd;

	*busy = 0;
	if((fd = open(name, ORDWR)) >= 0)
		return excl(fd);
	if(access(name, AEXIST) < 0){
		if((fd = create(name, ORDWR|OEXCL, DMEXCL|0666)) >= 0)
			return excl(fd);
		if(access(name, AEXIST) < 0)
			return -1;
		if((fd = open(name, ORDWR)) >= 0)
			return excl(fd);
	}
	/* there and not to be had: taken, as far as can be told */
	*busy = access(name, AEXIST) == 0;
	return -1;
}

static int
lockfile(int fd, Flock *f, int wait)
{
	Dir *d;
	Held **hp, *h;
	Range *r;
	char *name;
	int lfd, busy;

	if((d = dirfstat(fd)) == nil)
		return seterrno(Enolck);
	lock(&heldlk);
	hp = findheld(d);
	if((h = *hp) == nil){
		unlock(&heldlk);
		if((name = lockname(fd)) == nil){
			free(d);
			return seterrno(Enolck);
		}
		while((lfd = openexcl(name, &busy)) < 0 && busy && wait)
			sleep(50);
		free(name);
		if(lfd < 0){
			free(d);
			return seterrno(busy ? Eagain : Enolck);
		}
		lock(&heldlk);
		hp = findheld(d);
		if((h = *hp) != nil)	/* another thread got there first */
			close(lfd);
		else{
			h = mallocz(sizeof *h, 1);
			h->type = d->type;
			h->dev = d->dev;
			h->path = d->qid.path;
			h->fd = lfd;
			*hp = h;
		}
	}
	free(d);
	for(r = h->ranges; r != nil; r = r->next)
		if(r->start == f->start && r->len == f->len)
			break;
	if(r == nil){
		r = mallocz(sizeof *r, 1);
		r->start = f->start;
		r->len = f->len;
		r->next = h->ranges;
		h->ranges = r;
	}
	unlock(&heldlk);
	return 0;
}

/* whether the range [s, s+n) holds r; n 0 is to the end */
static int
within(vlong s, vlong n, Range *r)
{
	if(r->start < s)
		return 0;
	if(n == 0)
		return 1;
	return r->len != 0 && r->start + r->len <= s + n;
}

/* a range only partly unlocked stays locked: it keeps others out longer */
static int
unlockfile(int fd, Flock *f)
{
	Dir *d;
	Held **hp, *h;
	Range **rp, *r;

	if((d = dirfstat(fd)) == nil)
		return seterrno(Enolck);
	lock(&heldlk);
	hp = findheld(d);
	free(d);
	if((h = *hp) != nil){
		for(rp = &h->ranges; (r = *rp) != nil;)
			if(within(f->start, f->len, r)){
				*rp = r->next;
				free(r);
			}else
				rp = &r->next;
		if(h->ranges == nil){
			*hp = h->next;
			close(h->fd);
			free(h);
		}
	}
	unlock(&heldlk);
	return 0;
}

/* F_GETLK: our own locks keep nothing of ours out, others' all of it */
static int
testfile(int fd, Flock *f)
{
	Dir *d;
	char *name;
	int lfd, busy, mine;

	if((d = dirfstat(fd)) == nil)
		return seterrno(Enolck);
	lock(&heldlk);
	mine = *findheld(d) != nil;
	unlock(&heldlk);
	free(d);
	f->type = Funlck;
	if(mine)
		return 0;
	if((name = lockname(fd)) == nil)
		return seterrno(Enolck);
	lfd = openexcl(name, &busy);
	free(name);
	if(lfd >= 0)
		close(lfd);
	else if(busy){
		f->type = Fwrlck;
		f->whence = 0;
		f->start = 0;
		f->len = 0;
		f->pid = 0;
	}else
		return seterrno(Enolck);
	return 0;
}

int
__cxx_filelock(int fd, int cmd, void *v)
{
	Flock *f;

	f = v;
	if(f->whence != 0 && (f->whence != 1 || f->start != 0))
		return seterrno(Einval);	/* only from the start, or all */
	switch(cmd){
	case Fgetlk:
		return testfile(fd, f);
	case Fsetlk:
	case Fsetlkw:
		switch(f->type){
		case Frdlck:
		case Fwrlck:
			return lockfile(fd, f, cmd == Fsetlkw);
		case Funlck:
			return unlockfile(fd, f);
		}
	}
	return seterrno(Einval);
}
