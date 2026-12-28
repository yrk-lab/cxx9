/*
 * For C compiled by 5c, 6c, 7c or 8c (-p): what edg/include and include
 * expect a C++ compiler to have defined by itself.  stddef.h includes it,
 * and in C each header that needs it includes stddef.h.
 *
 * long is 32 bits on every Plan 9 target; what is as wide as a pointer
 * comes from u.h, so those limits can't be used in an #if.
 */
#ifndef nil	/* u.h has no guard of its own */
#include <u.h>
#endif

/* integers */
#define __CHAR_BIT__	8
#define __INT16_C(c)	c
#define __INT16_FMTd__	"hd"
#define __INT16_FMTi__	"hi"
#define __INT16_MAX__	32767
#define __INT16_TYPE__	short
#define __INT32_C(c)	c
#define __INT32_FMTd__	"d"
#define __INT32_FMTi__	"i"
#define __INT32_MAX__	2147483647
#define __INT32_TYPE__	int
#define __INT64_C(c)	c##LL
#define __INT64_FMTd__	"lld"
#define __INT64_FMTi__	"lli"
#define __INT64_MAX__	9223372036854775807LL
#define __INT64_TYPE__	long long
#define __INT8_C(c)	c
#define __INT8_FMTd__	"hhd"
#define __INT8_FMTi__	"hhi"
#define __INT8_MAX__	127
#define __INT8_TYPE__	signed char
#define __INTMAX_C(c)	c##LL
#define __INTMAX_FMTd__	"lld"
#define __INTMAX_FMTi__	"lli"
#define __INTMAX_MAX__	9223372036854775807LL
#define __INTMAX_TYPE__	long long
#define __INTPTR_FMTd__	"td"
#define __INTPTR_FMTi__	"ti"
#define __INTPTR_MAX__	((intptr)((usize)-1>>1))
#define __INTPTR_TYPE__	intptr
#define __INT_FAST16_FMTd__	"hd"
#define __INT_FAST16_FMTi__	"hi"
#define __INT_FAST16_MAX__	32767
#define __INT_FAST16_TYPE__	short
#define __INT_FAST32_FMTd__	"d"
#define __INT_FAST32_FMTi__	"i"
#define __INT_FAST32_MAX__	2147483647
#define __INT_FAST32_TYPE__	int
#define __INT_FAST64_FMTd__	"lld"
#define __INT_FAST64_FMTi__	"lli"
#define __INT_FAST64_MAX__	9223372036854775807LL
#define __INT_FAST64_TYPE__	long long
#define __INT_FAST8_FMTd__	"hhd"
#define __INT_FAST8_FMTi__	"hhi"
#define __INT_FAST8_MAX__	127
#define __INT_FAST8_TYPE__	signed char
#define __INT_LEAST16_FMTd__	"hd"
#define __INT_LEAST16_FMTi__	"hi"
#define __INT_LEAST16_MAX__	32767
#define __INT_LEAST16_TYPE__	short
#define __INT_LEAST32_FMTd__	"d"
#define __INT_LEAST32_FMTi__	"i"
#define __INT_LEAST32_MAX__	2147483647
#define __INT_LEAST32_TYPE__	int
#define __INT_LEAST64_FMTd__	"lld"
#define __INT_LEAST64_FMTi__	"lli"
#define __INT_LEAST64_MAX__	9223372036854775807LL
#define __INT_LEAST64_TYPE__	long long
#define __INT_LEAST8_FMTd__	"hhd"
#define __INT_LEAST8_FMTi__	"hhi"
#define __INT_LEAST8_MAX__	127
#define __INT_LEAST8_TYPE__	signed char
#define __INT_MAX__	2147483647
#define __LONG_LONG_MAX__	9223372036854775807LL
#define __LONG_MAX__	2147483647L
#define __PTRDIFF_MAX__	__INTPTR_MAX__
#define __SCHAR_MAX__	127
#define __SHRT_MAX__	32767
#define __SIG_ATOMIC_MAX__	2147483647
#define __SIZE_MAX__	((usize)-1)
#define __UINT16_C(c)	c
#define __UINT16_FMTX__	"hX"
#define __UINT16_FMTo__	"ho"
#define __UINT16_FMTu__	"hu"
#define __UINT16_FMTx__	"hx"
#define __UINT16_MAX__	65535
#define __UINT16_TYPE__	unsigned short
#define __UINT32_C(c)	c##U
#define __UINT32_FMTX__	"X"
#define __UINT32_FMTo__	"o"
#define __UINT32_FMTu__	"u"
#define __UINT32_FMTx__	"x"
#define __UINT32_MAX__	4294967295U
#define __UINT32_TYPE__	unsigned int
#define __UINT64_C(c)	c##ULL
#define __UINT64_FMTX__	"llX"
#define __UINT64_FMTo__	"llo"
#define __UINT64_FMTu__	"llu"
#define __UINT64_FMTx__	"llx"
#define __UINT64_MAX__	18446744073709551615ULL
#define __UINT64_TYPE__	unsigned long long
#define __UINT8_C(c)	c
#define __UINT8_FMTX__	"hhX"
#define __UINT8_FMTo__	"hho"
#define __UINT8_FMTu__	"hhu"
#define __UINT8_FMTx__	"hhx"
#define __UINT8_MAX__	255
#define __UINT8_TYPE__	unsigned char
#define __UINTMAX_C(c)	c##ULL
#define __UINTMAX_FMTX__	"llX"
#define __UINTMAX_FMTo__	"llo"
#define __UINTMAX_FMTu__	"llu"
#define __UINTMAX_FMTx__	"llx"
#define __UINTMAX_MAX__	18446744073709551615ULL
#define __UINTMAX_TYPE__	unsigned long long
#define __UINTPTR_FMTX__	"zX"
#define __UINTPTR_FMTo__	"zo"
#define __UINTPTR_FMTu__	"zu"
#define __UINTPTR_FMTx__	"zx"
#define __UINTPTR_MAX__	((uintptr)-1)
#define __UINTPTR_TYPE__	uintptr
#define __UINT_FAST16_FMTX__	"hX"
#define __UINT_FAST16_FMTo__	"ho"
#define __UINT_FAST16_FMTu__	"hu"
#define __UINT_FAST16_FMTx__	"hx"
#define __UINT_FAST16_MAX__	65535
#define __UINT_FAST16_TYPE__	unsigned short
#define __UINT_FAST32_FMTX__	"X"
#define __UINT_FAST32_FMTo__	"o"
#define __UINT_FAST32_FMTu__	"u"
#define __UINT_FAST32_FMTx__	"x"
#define __UINT_FAST32_MAX__	4294967295U
#define __UINT_FAST32_TYPE__	unsigned int
#define __UINT_FAST64_FMTX__	"llX"
#define __UINT_FAST64_FMTo__	"llo"
#define __UINT_FAST64_FMTu__	"llu"
#define __UINT_FAST64_FMTx__	"llx"
#define __UINT_FAST64_MAX__	18446744073709551615ULL
#define __UINT_FAST64_TYPE__	unsigned long long
#define __UINT_FAST8_FMTX__	"hhX"
#define __UINT_FAST8_FMTo__	"hho"
#define __UINT_FAST8_FMTu__	"hhu"
#define __UINT_FAST8_FMTx__	"hhx"
#define __UINT_FAST8_MAX__	255
#define __UINT_FAST8_TYPE__	unsigned char
#define __UINT_LEAST16_FMTX__	"hX"
#define __UINT_LEAST16_FMTo__	"ho"
#define __UINT_LEAST16_FMTu__	"hu"
#define __UINT_LEAST16_FMTx__	"hx"
#define __UINT_LEAST16_MAX__	65535
#define __UINT_LEAST16_TYPE__	unsigned short
#define __UINT_LEAST32_FMTX__	"X"
#define __UINT_LEAST32_FMTo__	"o"
#define __UINT_LEAST32_FMTu__	"u"
#define __UINT_LEAST32_FMTx__	"x"
#define __UINT_LEAST32_MAX__	4294967295U
#define __UINT_LEAST32_TYPE__	unsigned int
#define __UINT_LEAST64_FMTX__	"llX"
#define __UINT_LEAST64_FMTo__	"llo"
#define __UINT_LEAST64_FMTu__	"llu"
#define __UINT_LEAST64_FMTx__	"llx"
#define __UINT_LEAST64_MAX__	18446744073709551615ULL
#define __UINT_LEAST64_TYPE__	unsigned long long
#define __UINT_LEAST8_FMTX__	"hhX"
#define __UINT_LEAST8_FMTo__	"hho"
#define __UINT_LEAST8_FMTu__	"hhu"
#define __UINT_LEAST8_FMTx__	"hhx"
#define __UINT_LEAST8_MAX__	255
#define __UINT_LEAST8_TYPE__	unsigned char
#define __WCHAR_MAX__	2147483647
#define __WINT_MAX__	4294967295U

/* floating point */
#define __DBL_DECIMAL_DIG__	17
#define __DBL_DENORM_MIN__	4.9406564584124654e-324
#define __DBL_DIG__	15
#define __DBL_EPSILON__	2.2204460492503131e-16
#define __DBL_MANT_DIG__	53
#define __DBL_MAX_10_EXP__	308
#define __DBL_MAX_EXP__	1024
#define __DBL_MAX__	1.7976931348623157e+308
#define __DBL_MIN_10_EXP__	(-307)
#define __DBL_MIN_EXP__	(-1021)
#define __DBL_MIN__	2.2250738585072014e-308
#define __DECIMAL_DIG__	__LDBL_DECIMAL_DIG__
#define __FLT_DECIMAL_DIG__	9
#define __FLT_DENORM_MIN__	1.40129846e-45F
#define __FLT_DIG__	6
#define __FLT_EPSILON__	1.19209290e-7F
#define __FLT_MANT_DIG__	24
#define __FLT_MAX_10_EXP__	38
#define __FLT_MAX_EXP__	128
#define __FLT_MAX__	3.40282347e+38F
#define __FLT_MIN_10_EXP__	(-37)
#define __FLT_MIN_EXP__	(-125)
#define __FLT_MIN__	1.17549435e-38F
#define __FLT_RADIX__	2
#define __LDBL_DECIMAL_DIG__	17
#define __LDBL_DENORM_MIN__	4.9406564584124654e-324
#define __LDBL_DIG__	15
#define __LDBL_EPSILON__	2.2204460492503131e-16
#define __LDBL_MANT_DIG__	53
#define __LDBL_MAX_10_EXP__	308
#define __LDBL_MAX_EXP__	1024
#define __LDBL_MAX__	1.7976931348623157e+308
#define __LDBL_MIN_10_EXP__	(-307)
#define __LDBL_MIN_EXP__	(-1021)
#define __LDBL_MIN__	2.2250738585072014e-308

/* math.h's, by libc's isNaN and isInf and rt/math.c */
extern int	isNaN(double);
extern int	isInf(double, int);
extern double	NaN(void);
extern double	Inf(int);
extern int	__builtin_isfinite(double);
extern int	__builtin_isnormal(double);
extern int	__builtin_signbit(double);
#define __builtin_huge_val()	Inf(1)
#define __builtin_huge_valf()	((float)Inf(1))
#define __builtin_huge_vall()	Inf(1)
#define __builtin_inff()	((float)Inf(1))
#define __builtin_nanf(s)	((float)NaN())
#define __builtin_isnan(x)	isNaN(x)
#define __builtin_isinf(x)	isInf(x, 0)
#define __builtin_fpclassify(nan, inf, normal, sub, zero, x)\
	(isNaN(x) ? (nan) : isInf(x, 0) ? (inf) : (x) == 0 ? (zero) :\
	__builtin_isnormal(x) ? (normal) : (sub))
/* 6c's own comparisons can be true of a NaN */
#define __builtin_isunordered(x, y)	(isNaN(x) || isNaN(y))
#define __builtin_isgreater(x, y)	(!__builtin_isunordered(x, y) && (x) > (y))
#define __builtin_isgreaterequal(x, y)	(!__builtin_isunordered(x, y) && (x) >= (y))
#define __builtin_isless(x, y)	(!__builtin_isunordered(x, y) && (x) < (y))
#define __builtin_islessequal(x, y)	(!__builtin_isunordered(x, y) && (x) <= (y))
#define __builtin_islessgreater(x, y)	(!__builtin_isunordered(x, y) && (x) != (y))
