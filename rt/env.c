/*
 * POSIX environ: the variables in /env when the program starts, as
 * name=value.  rc's lists have 0 bytes between their words; here they
 * are 1 bytes, as in APE.  rc's functions are left out.
 *
 * As on Unix, what the program changes is its own and its children's:
 * it has a copy of its parent's environment.  Programs that look for
 * commands read PATH; without one, it is made from $path.  The name of
 * the shared memory segment that a program and its children share is
 * chosen here too, before any child starts (rt/shm.c).
 */
#include <u.h>
#include <libc.h>

char	**environ;

static char*
envvar(Dir *d)
{
	char *v, *p, *e, *path;
	int fd;
	long n;

	path = smprint("/env/%s", d->name);
	if(path == nil)
		return nil;
	fd = open(path, OREAD);
	free(path);
	if(fd < 0)
		return nil;
	v = malloc(strlen(d->name) + 1 + d->length + 1);
	if(v == nil){
		close(fd);
		return nil;
	}
	p = v + sprint(v, "%s=", d->name);
	n = readn(fd, p, d->length);
	close(fd);
	e = p + (n > 0 ? n : 0);
	if(e > p && e[-1] == 0)
		e--;
	*e = 0;
	for(; p < e; p++)
		if(*p == 0)
			*p = 1;
	return v;
}

extern void	__cxx_shmname(void);	/* rt/shm.c */

/* $path's directories with colons between */
static void
unixpath(void)
{
	char *v, *p;
	long n;
	int fd;

	if(access("/env/PATH", AEXIST) == 0 || (fd = open("/env/path", OREAD)) < 0)
		return;
	v = malloc(8192);
	n = v != nil ? readn(fd, v, 8191) : -1;
	close(fd);
	if(n > 0){
		if(v[n-1] == 0)
			n--;
		v[n] = 0;
		for(p = v; p < v+n; p++)
			if(*p == 0)
				*p = ':';
		putenv("PATH", v);
	}
	free(v);
}

/* run before main (clang/callmain.c, edg/main.c) */
void
__cxx_envsetup(void)
{
	Dir *d;
	long i, n, k;
	int fd;

	rfork(RFENVG);
	unixpath();
	__cxx_shmname();
	d = nil;
	n = 0;
	fd = open("/env", OREAD);
	if(fd >= 0){
		n = dirreadall(fd, &d);
		close(fd);
	}
	if(n < 0)
		n = 0;
	environ = malloc((n+1) * sizeof(char*));
	if(environ == nil){
		free(d);
		return;
	}
	k = 0;
	for(i = 0; i < n; i++)
		if(strncmp(d[i].name, "fn#", 3) != 0)
			if((environ[k] = envvar(&d[i])) != nil)
				k++;
	environ[k] = nil;
	free(d);
}
