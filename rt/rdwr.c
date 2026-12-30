/*
 * read and write in place of libc's, which call pread and pwrite too:
 * net.c, once the program has a socket or has waited for an fd, has them
 * go through it, as it may hold what was read from the fd.  A program
 * without either doesn't bring net.c.
 */
#include <u.h>
#include <libc.h>

/* net.c's, from its first socket on */
long	(*__cxx_sockread)(int, void*, long);
long	(*__cxx_sockwrite)(int, void*, long);
int	(*__cxx_sockclose)(int);

extern void	__cxx_seterrno(void);	/* posix.c */

long
read(int fd, void *b, long n)
{
	long r;

	if(__cxx_sockread != nil)
		return (*__cxx_sockread)(fd, b, n);
	r = pread(fd, b, n, -1LL);
	if(r < 0)
		__cxx_seterrno();
	return r;
}

long
write(int fd, void *b, long n)
{
	long r;

	if(__cxx_sockwrite != nil)
		return (*__cxx_sockwrite)(fd, b, n);
	r = pwrite(fd, b, n, -1LL);
	if(r < 0)
		__cxx_seterrno();
	return r;
}

/* stdio.c's close */
int
__cxx_fdclose(int fd)
{
	if(__cxx_sockclose != nil)
		return (*__cxx_sockclose)(fd);
	return close(fd);
}
