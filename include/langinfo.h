/*
 * POSIX langinfo.h, for libc++'s locale.cpp: only the "C" locale,
 * whose codeset rt/locale.c gives.
 */
#ifndef _LANGINFO_H
#define _LANGINFO_H

typedef int nl_item;

#define CODESET	0

#ifdef __cplusplus
extern "C" {
#endif
char	*nl_langinfo(nl_item);
#ifdef __cplusplus
}
#endif

#endif
