#ifndef __EDG9_STRING_H
#define __EDG9_STRING_H
#include <stddef.h>

extern "C" {
void*	memcpy(void*, const void*, usize);
void*	memmove(void*, const void*, usize);
void*	memset(void*, int, usize);
int	memcmp(const void*, const void*, usize);
int	strcmp(const char*, const char*);
long	strlen(const char*);
char*	strcpy(char*, const char*);
}

#endif
