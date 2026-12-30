/*
 * ISO C stdlib.h over the native libc.  Where libc has the function
 * the declaration is libc's; the rest are in rt/.
 */
#ifndef __CXX_STDLIB_H
#define __CXX_STDLIB_H
#include <stddef.h>

#define EXIT_SUCCESS	0
#define EXIT_FAILURE	1
#define RAND_MAX	0x7fff	/* libc's rand is lrand()&0x7fff */
#define MB_CUR_MAX	4		/* UTFmax */

#ifdef __cplusplus
extern "C" {
#endif
typedef struct { int quot, rem; } div_t;
typedef struct { long quot, rem; } ldiv_t;
typedef struct { long long quot, rem; } lldiv_t;

/* the native malloc's size is 32 bits: rt/memalign.c's refuse a larger one */
#define malloc	__cxx_malloc
#define calloc	__cxx_calloc
#define realloc	__cxx_realloc
void*	malloc(size_t);
void*	calloc(size_t, size_t);
void*	realloc(void*, size_t);
void	free(void*);
void*	aligned_alloc(size_t, size_t);
int	posix_memalign(void**, size_t, size_t);	/* rt/memalign.c */
void	abort(void);
int	atexit(void(*)(void));
int	at_quick_exit(void(*)(void));
void	exit(int);		/* rt/exit.c */
void	_Exit(int);
void	quick_exit(int);
char*	getenv(const char*);
int	setenv(const char*, const char*, int);	/* rt/unix.c */
int	unsetenv(const char*);
int	system(const char*);
unsigned int	arc4random(void);	/* rt/stdlib.c: truerand(2) */
double	atof(const char*);
int	atoi(const char*);
long	atol(const char*);
long long	atoll(const char*);
/*
 * The native strtol and friends saturate on overflow but leave errno
 * alone; the ISO ones, which set ERANGE, are rt/strto.c's.
 */
#define strtol	__cxx_strtol
#define strtoul	__cxx_strtoul
#define strtoll	__cxx_strtoll
#define strtoull	__cxx_strtoull
double	strtod(const char*, char**);
float	strtof(const char*, char**);
long double	strtold(const char*, char**);
long	strtol(const char*, char**, int);
long long	strtoll(const char*, char**, int);
unsigned long	strtoul(const char*, char**, int);
unsigned long long	strtoull(const char*, char**, int);
int	rand(void);
void	srand(unsigned);
void*	bsearch(const void*, const void*, size_t, size_t, int(*)(const void*, const void*));
void	qsort(void*, size_t, size_t, int(*)(const void*, const void*));
int	abs(int);
long	labs(long);
long long	llabs(long long);
div_t	div(int, int);
ldiv_t	ldiv(long, long);
lldiv_t	lldiv(long long, long long);
int	mblen(const char*, size_t);
int	mbtowc(wchar_t*, const char*, size_t);
int	wctomb(char*, wchar_t);
size_t	mbstowcs(wchar_t*, const char*, size_t);
size_t	wcstombs(char*, const wchar_t*, size_t);
char*	realpath(const char*, char*);	/* POSIX, rt/posix.c */
int	mkstemp(char*);	/* POSIX (rt/posix.c) */
int	mkostemp(char*, int);
char*	mkdtemp(char*);
#ifdef __cplusplus
}
#endif

#endif
