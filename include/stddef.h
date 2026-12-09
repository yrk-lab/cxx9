/*
 * The ISO C names that EDG's runtime (lib_src) and C++ code use,
 * declared over the native Plan 9 libc.  size_t is usize, so it is
 * as wide as a pointer on every architecture.
 */
#ifndef __EDG9_STDDEF_H
#define __EDG9_STDDEF_H
/* usize and intptr come from u.h, included first, as for libc.h */

typedef usize size_t;
typedef intptr ptrdiff_t;
/* the strictest alignment: 8 on 64-bit, 4 on 32-bit */
typedef struct { long long __ll; double __d; } max_align_t;

#define NULL 0
#define offsetof(t, m) ((size_t)__INTADDR__(&(((t*)0)->m)))

#endif
