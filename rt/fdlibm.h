/*
 * What Sun's fdlibm wants, for its functions here: acos acosh asin
 * asinh atan atan2 atanh cbrt ceil cos cosh exp expm1 floor fmod
 * hypot log log10 log1p pow scalbn sin sinh tan tanh, and the k and
 * rem files under them; fabs is ours.  They stand in for libc's,
 * which are wrong for 0, infinity, NaN and large numbers, or are
 * missing from it.
 * kencc's -x is 0-x, so where x may be 0 it's copysign(x, -1).
 */
#include <u.h>
#include <libc.h>

#define EXTRACT_WORDS(h, l, d)	do{ FPdbleword _w; _w.x = (d); (h) = _w.hi; (l) = _w.lo; }while(0)
#define GET_HIGH_WORD(h, d)	do{ FPdbleword _w; _w.x = (d); (h) = _w.hi; }while(0)
#define GET_LOW_WORD(l, d)	do{ FPdbleword _w; _w.x = (d); (l) = _w.lo; }while(0)
#define INSERT_WORDS(d, h, l)	do{ FPdbleword _w; _w.hi = (h); _w.lo = (l); (d) = _w.x; }while(0)
#define SET_HIGH_WORD(d, h)	do{ FPdbleword _w; _w.x = (d); _w.hi = (h); (d) = _w.x; }while(0)
#define SET_LOW_WORD(d, l)	do{ FPdbleword _w; _w.x = (d); _w.lo = (l); (d) = _w.x; }while(0)

extern double	copysign(double, double);
extern double	expm1(double);
extern double	log1p(double);
extern double	rint(double);
extern double	scalbn(double, int);
extern double	__kernel_cos(double, double);
extern double	__kernel_sin(double, double, int);
extern double	__kernel_tan(double, double, int);
extern int	__kernel_rem_pio2(double*, double*, int, int, int, const int*);
extern int	__rem_pio2(double, double*);
