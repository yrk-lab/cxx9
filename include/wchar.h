/*
 * ISO C wchar.h, as far as the C++ library uses it without wide
 * characters (_LIBCPP_HAS_NO_WIDE_CHARACTERS): mbstate_t and the
 * multibyte conversions.  wchar_t is a 32-bit int, as a Rune.
 */
#ifndef __EDG9_WCHAR_H
#define __EDG9_WCHAR_H
#include <stddef.h>
#include <uchar.h>

#define WEOF	((wint_t)-1)

extern "C" {
typedef unsigned int wint_t;
size_t	mbrlen(const char*, size_t, mbstate_t*);
size_t	mbrtowc(wchar_t*, const char*, size_t, mbstate_t*);
size_t	wcrtomb(char*, wchar_t, mbstate_t*);
int	mbsinit(const mbstate_t*);
size_t	mbsrtowcs(wchar_t*, const char**, size_t, mbstate_t*);
size_t	wcsrtombs(char*, const wchar_t**, size_t, mbstate_t*);
wint_t	btowc(int);
int	wctob(wint_t);
size_t	wcslen(const wchar_t*);
wchar_t*	wmemcpy(wchar_t*, const wchar_t*, size_t);
wchar_t*	wmemmove(wchar_t*, const wchar_t*, size_t);
wchar_t*	wmemset(wchar_t*, wchar_t, size_t);
int	wmemcmp(const wchar_t*, const wchar_t*, size_t);
wchar_t*	wmemchr(const wchar_t*, wchar_t, size_t);
}

#endif
