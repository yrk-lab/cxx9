/* POSIX strings.h (rt/string.c) */
#ifndef __CXX_STRINGS_H
#define __CXX_STRINGS_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
int	strcasecmp(const char*, const char*);
int	strncasecmp(const char*, const char*, size_t);
#ifdef __cplusplus
}
#endif

#endif
