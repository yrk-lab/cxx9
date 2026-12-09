/*
 * Just what EDG's runtime prints with (error.c): a FILE is a file
 * descriptor; rt/stdio.c writes with fmt(2).
 */
#ifndef __EDG9_STDIO_H
#define __EDG9_STDIO_H
#include <stddef.h>

extern "C" {
typedef struct FILE FILE;
extern FILE	*stdout;
extern FILE	*stderr;
int	fprintf(FILE*, const char*, ...);
int	printf(const char*, ...);
int	fflush(FILE*);
}

#endif
