/* glibc's malloc.h: what a block holds (rt/memalign.c, libc's msize) */
#ifndef __CXX_MALLOC_H
#define __CXX_MALLOC_H
#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif
size_t	malloc_usable_size(void*);
#ifdef __cplusplus
}
#endif

#endif
