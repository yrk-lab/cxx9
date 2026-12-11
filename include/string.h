/* ISO C string.h over the native libc; the rest are in rt/ */
#ifndef __EDG9_STRING_H
#define __EDG9_STRING_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
void*	memcpy(void*, const void*, usize);
void*	memmove(void*, const void*, usize);
void*	memset(void*, int, usize);
int	memcmp(const void*, const void*, usize);
void*	memchr(const void*, int, usize);
char*	strcpy(char*, const char*);
char*	strncpy(char*, const char*, long);
char*	strcat(char*, const char*);
char*	strncat(char*, const char*, long);
int	strcmp(const char*, const char*);
int	strncmp(const char*, const char*, long);
int	strcoll(const char*, const char*);
size_t	strxfrm(char*, const char*, size_t);
char*	strchr(const char*, int);
char*	strrchr(const char*, int);
long	strspn(const char*, const char*);
long	strcspn(const char*, const char*);
char*	strpbrk(const char*, const char*);
char*	strstr(const char*, const char*);
char*	strtok(char*, const char*);
char*	strerror(int);
char*	strsignal(int);
int	strerror_r(int, char*, size_t);
long	strlen(const char*);
#ifdef __cplusplus
}
#endif

#endif
