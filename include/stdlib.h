#ifndef __EDG9_STDLIB_H
#define __EDG9_STDLIB_H
#include <stddef.h>

extern "C" {
void*	malloc(ulong);
void*	calloc(ulong, ulong);
void*	realloc(void*, ulong);
void	free(void*);
void	abort(void);
int	atexit(void(*)(void));
void	exit(int);		/* rt/exit.c */
char*	getenv(char*);
int	posix_memalign(void**, size_t, size_t);	/* rt/memalign.c */
}

#endif
