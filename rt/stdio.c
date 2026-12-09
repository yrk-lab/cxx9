/*
 * ISO stdio for EDG's runtime (include/stdio.h): a FILE* is a file
 * descriptor plus one.  Unbuffered; the runtime prints only when it
 * reports an error.
 */
#include <u.h>
#include <libc.h>

typedef struct FILE FILE;

FILE	*stdout = (FILE*)2;
FILE	*stderr = (FILE*)3;

int
fprintf(FILE *f, char *fmt, ...)
{
	va_list arg;
	int n;

	va_start(arg, fmt);
	n = vfprint((uintptr)f-1, fmt, arg);
	va_end(arg);
	return n;
}

int
printf(char *fmt, ...)
{
	va_list arg;
	int n;

	va_start(arg, fmt);
	n = vfprint(1, fmt, arg);
	va_end(arg);
	return n;
}

int
fflush(FILE*)
{
	return 0;
}
