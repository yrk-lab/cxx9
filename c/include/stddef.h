/*
 * ISO C stddef.h for C.  A C program includes none of Plan 9's headers,
 * so u.h's types come from here.
 */
#ifndef __CXX_STDDEF_H
#define __CXX_STDDEF_H
#include <__cxx_cc.h>

typedef usize size_t;	/* as wide as a pointer, unlike libc's ulong */
typedef intptr ptrdiff_t;
/* the strictest alignment: 8 on 64-bit, 4 on 32-bit */
typedef struct { long long __ll; double __d; } max_align_t;
typedef int wchar_t;	/* a Rune's width, as in C++ */

#define NULL	((void*)0)
#define offsetof(t, m)	((size_t)&((t*)0)->m)

#endif
