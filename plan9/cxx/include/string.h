/* ISO C string.h over the native libc; the rest are in rt/ */
#ifndef __CXX_STRING_H
#define __CXX_STRING_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
void*	memcpy(void*, const void*, size_t);
void*	memmove(void*, const void*, size_t);
void*	memset(void*, int, size_t);
int	memcmp(const void*, const void*, size_t);
void*	memchr(const void*, int, size_t);
char*	strcpy(char*, const char*);
char*	strncpy(char*, const char*, size_t);
char*	strcat(char*, const char*);
char*	strncat(char*, const char*, size_t);
int	strcmp(const char*, const char*);
int	strncmp(const char*, const char*, size_t);
int	strcoll(const char*, const char*);
size_t	strxfrm(char*, const char*, size_t);
char*	strchr(const char*, int);
char*	strrchr(const char*, int);
size_t	strspn(const char*, const char*);
size_t	strcspn(const char*, const char*);
char*	strpbrk(const char*, const char*);
char*	strstr(const char*, const char*);
char*	strtok(char*, const char*);
char*	strdup(const char*);	/* POSIX */
char*	strerror(int);
char*	strsignal(int);
int	strerror_r(int, char*, size_t);
size_t	strlen(const char*);
#ifdef __cplusplus
}
#endif

#endif
