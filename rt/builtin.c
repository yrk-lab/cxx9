/*
 * The compiler builtins that the generated C still calls, with the
 * prototypes EDG gives them (edg/patch: kencc declares them like any
 * other function).  size_t is usize; long is 32 bits everywhere.
 */
#include <u.h>
#include <libc.h>

void*
__builtin_memcpy(void *d, void *s, usize n)
{
	return memmove(d, s, n);
}

void*
__builtin_memmove(void *d, void *s, usize n)
{
	return memmove(d, s, n);
}

void*
__builtin_memset(void *d, int c, usize n)
{
	return memset(d, c, n);
}

int
__builtin_memcmp(void *a, void *b, usize n)
{
	return memcmp(a, b, n);
}

void*
__builtin_memchr(void *s, int c, usize n)
{
	return memchr(s, c, n);
}

char*
__builtin_char_memchr(char *s, int c, usize n)
{
	return memchr(s, c, n);
}

usize
__builtin_strlen(char *s)
{
	return strlen(s);
}

int
__builtin_strcmp(char *a, char *b)
{
	return strcmp(a, b);
}

void
__builtin_abort(void)
{
	abort();
}

void
__builtin_trap(void)
{
	abort();
}

static int
popcount64(uvlong x)
{
	int n;

	for(n = 0; x != 0; x &= x-1)
		n++;
	return n;
}

static int
clz64(uvlong x, int bits)
{
	int n;

	for(n = 0; n < bits && (x & 1ULL<<(bits-1-n)) == 0; n++)
		;
	return n;
}

static int
ctz64(uvlong x, int bits)
{
	int n;

	for(n = 0; n < bits && (x & 1ULL<<n) == 0; n++)
		;
	return n;
}

int __builtin_popcount(uint x) { return popcount64(x); }
int __builtin_popcountl(ulong x) { return popcount64(x); }
int __builtin_popcountll(uvlong x) { return popcount64(x); }
int __builtin_clz(uint x) { return clz64(x, 8*sizeof x); }
int __builtin_clzl(ulong x) { return clz64(x, 8*sizeof x); }
int __builtin_clzll(uvlong x) { return clz64(x, 8*sizeof x); }
int __builtin_ctz(uint x) { return ctz64(x, 8*sizeof x); }
int __builtin_ctzl(ulong x) { return ctz64(x, 8*sizeof x); }
int __builtin_ctzll(uvlong x) { return ctz64(x, 8*sizeof x); }

double __builtin_ceil(double x) { return ceil(x); }
float __builtin_ceilf(float x) { return ceil(x); }
double __builtin_ceill(double x) { return ceil(x); }
double __builtin_floor(double x) { return floor(x); }
float __builtin_floorf(float x) { return floor(x); }
double __builtin_floorl(double x) { return floor(x); }

/* over rt/math.c */
extern double trunc(double), round(double);
float __builtin_fabsf(float x) { return fabs(x); }
float __builtin_fmodf(float x, float y) { return fmod(x, y); }
float __builtin_powf(float x, float y) { return pow(x, y); }
float __builtin_atan2f(float y, float x) { return atan2(y, x); }
double __builtin_trunc(double x) { return trunc(x); }
double __builtin_round(double x) { return round(x); }

char*
__builtin_strstr(char *s, char *t)
{
	return strstr(s, t);
}

/* the wide ones, over rt/misc.c and rt/wchar.c; wchar_t is an int */
extern usize wcslen(int*);
extern int wcscmp(int*, int*);
extern int wcsncmp(int*, int*, usize);
extern int *wcschr(int*, int);
extern int *wmemcpy(int*, int*, usize);
extern int *wmemmove(int*, int*, usize);
extern int wmemcmp(int*, int*, usize);
extern int *wmemchr(int*, int, usize);

usize
__builtin_wcslen(int *s)
{
	return wcslen(s);
}

int
__builtin_wcscmp(int *a, int *b)
{
	return wcscmp(a, b);
}

int
__builtin_wcsncmp(int *a, int *b, usize n)
{
	return wcsncmp(a, b, n);
}

int*
__builtin_wcschr(int *s, int c)
{
	return wcschr(s, c);
}

int*
__builtin_wmemcpy(int *d, int *s, usize n)
{
	return wmemcpy(d, s, n);
}

int*
__builtin_wmemmove(int *d, int *s, usize n)
{
	return wmemmove(d, s, n);
}

int
__builtin_wmemcmp(int *a, int *b, usize n)
{
	return wmemcmp(a, b, n);
}

int*
__builtin_wmemchr(int *s, int c, usize n)
{
	return wmemchr(s, c, n);
}

/*
 * The classification builtins that EDG declares itself when it does
 * not fold them (long double is double)
 */
int
__builtin_isnan(double x)
{
	return isNaN(x);
}

int
__builtin_isnanf(float x)
{
	return isNaN(x);
}

int
__builtin_isnanl(double x)
{
	return isNaN(x);
}

int
__builtin_isinf(double x)
{
	return isInf(x, 0);
}

int
__builtin_isinff(float x)
{
	return isInf(x, 0);
}

int
__builtin_isinfl(double x)
{
	return isInf(x, 0);
}

int
__builtin_isfinite(double x)
{
	return !isNaN(x) && !isInf(x, 0);
}

int
__builtin_isnormal(double x)
{
	if(x < 0)
		x = -x;
	return __builtin_isfinite(x) && x >= 2.2250738585072014e-308;
}
