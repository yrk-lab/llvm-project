/*
 * The system's libc.h, for C++.  Where the ISO C headers declare the same
 * function with other types (const, size_t), theirs is the one that C++
 * code gets: libc.h's goes by a name nobody uses.  As in C, u.h is to be
 * included first.
 */
#ifndef __CXX_LIBC_H
#define __CXX_LIBC_H
#include <math.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define memccpy	__libc_memccpy
#define memset	__libc_memset
#define memcmp	__libc_memcmp
#define memcpy	__libc_memcpy
#define memmove	__libc_memmove
#define memchr	__libc_memchr
#define strcat	__libc_strcat
#define strchr	__libc_strchr
#define strcmp	__libc_strcmp
#define strcpy	__libc_strcpy
#define strdup	__libc_strdup
#define strncat	__libc_strncat
#define strncpy	__libc_strncpy
#define strncmp	__libc_strncmp
#define strpbrk	__libc_strpbrk
#define strrchr	__libc_strrchr
#define strtok	__libc_strtok
#define strlen	__libc_strlen
#define strspn	__libc_strspn
#define strcspn	__libc_strcspn
#define strstr	__libc_strstr
#define malloc	__libc_malloc
#define calloc	__libc_calloc
#define realloc	__libc_realloc
#define srand	__libc_srand
#define atof	__libc_atof
#define atoi	__libc_atoi
#define atol	__libc_atol
#define atoll	__libc_atoll
#define getenv	__libc_getenv
#define qsort	__libc_qsort
#define strtod	__libc_strtod
#define strtol	__libc_strtol
#define strtoul	__libc_strtoul
#define strtoll	__libc_strtoll
#define strtoull	__libc_strtoull
#define time	__libc_time
#define access	__libc_access
#define chdir	__libc_chdir
#define remove	__libc_remove
#define read	__libc_read
#define write	__libc_write
#define perror	__libc_perror
#define setjmp	__libc_setjmp
#define longjmp	__libc_longjmp

#include_next <libc.h>

#undef memccpy
#undef memset
#undef memcmp
#undef memcpy
#undef memmove
#undef memchr
#undef strcat
#undef strchr
#undef strcmp
#undef strcpy
#undef strdup
#undef strncat
#undef strncpy
#undef strncmp
#undef strpbrk
#undef strrchr
#undef strtok
#undef strlen
#undef strspn
#undef strcspn
#undef strstr
#undef malloc
#undef calloc
#undef realloc
#undef srand
#undef atof
#undef atoi
#undef atol
#undef atoll
#undef getenv
#undef qsort
#undef strtod
#undef strtol
#undef strtoul
#undef strtoll
#undef strtoull
#undef time
#undef access
#undef chdir
#undef remove
#undef read
#undef write
#undef perror
#undef setjmp
#undef longjmp

#endif
