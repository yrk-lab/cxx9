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

/* the library functions; long double is double */
extern double trunc(double), round(double), hypot(double, double), copysign(double, double);
extern float modff(float, float*);
double __builtin_fabs(double x) { return fabs(x); }
float __builtin_fabsf(float x) { return fabs(x); }
double __builtin_fabsl(double x) { return fabs(x); }
double __builtin_sqrt(double x) { return sqrt(x); }
float __builtin_sqrtf(float x) { return sqrt(x); }
double __builtin_sqrtl(double x) { return sqrt(x); }
double __builtin_exp(double x) { return exp(x); }
float __builtin_expf(float x) { return exp(x); }
double __builtin_log(double x) { return log(x); }
float __builtin_logf(float x) { return log(x); }
double __builtin_logl(double x) { return log(x); }
double __builtin_log10(double x) { return log10(x); }
float __builtin_log10f(float x) { return log10(x); }
double __builtin_pow(double x, double y) { return pow(x, y); }
float __builtin_powf(float x, float y) { return pow(x, y); }
double __builtin_sin(double x) { return sin(x); }
float __builtin_sinf(float x) { return sin(x); }
double __builtin_cos(double x) { return cos(x); }
float __builtin_cosf(float x) { return cos(x); }
double __builtin_tan(double x) { return tan(x); }
float __builtin_tanf(float x) { return tan(x); }
double __builtin_asin(double x) { return asin(x); }
float __builtin_asinf(float x) { return asin(x); }
double __builtin_acos(double x) { return acos(x); }
float __builtin_acosf(float x) { return acos(x); }
double __builtin_atan(double x) { return atan(x); }
float __builtin_atanf(float x) { return atan(x); }
double __builtin_atan2(double y, double x) { return atan2(y, x); }
float __builtin_atan2f(float y, float x) { return atan2(y, x); }
double __builtin_fmod(double x, double y) { return fmod(x, y); }
float __builtin_fmodf(float x, float y) { return fmod(x, y); }
double __builtin_round(double x) { return round(x); }
float __builtin_roundf(float x) { return round(x); }
double __builtin_trunc(double x) { return trunc(x); }
float __builtin_truncf(float x) { return trunc(x); }
double __builtin_frexp(double x, int *e) { return frexp(x, e); }
float __builtin_frexpf(float x, int *e) { return frexp(x, e); }
double __builtin_ldexp(double x, int e) { return ldexp(x, e); }
float __builtin_ldexpf(float x, int e) { return ldexp(x, e); }
double __builtin_hypot(double x, double y) { return hypot(x, y); }
float __builtin_hypotf(float x, float y) { return hypot(x, y); }
double __builtin_copysign(double x, double y) { return copysign(x, y); }
float __builtin_copysignf(float x, float y) { return copysign(x, y); }
float __builtin_modff(float x, float *i) { return modff(x, i); }
vlong __builtin_llabs(vlong n) { return n < 0 ? -n : n; }
long __builtin_expect(long x, long) { return x; }

char*
__builtin_strchr(char *s, int c)
{
	return strchr(s, c);
}

char*
__builtin_strrchr(char *s, int c)
{
	return strrchr(s, c);
}

char*
__builtin_strstr(char *s, char *t)
{
	return strstr(s, t);
}

int
__builtin_strncmp(char *a, char *b, usize n)
{
	return strncmp(a, b, n);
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
__builtin_signbit(double x)
{
	uvlong u;

	memmove(&u, &x, sizeof u);
	return u>>63;
}

int
__builtin_isnormal(double x)
{
	if(x < 0)
		x = -x;
	return __builtin_isfinite(x) && x >= 2.2250738585072014e-308;
}
