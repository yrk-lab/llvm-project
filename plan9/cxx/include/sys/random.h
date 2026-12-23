/* POSIX getentropy, from the kernel's random numbers (rt/stdlib.c) */
#ifndef __CXX_SYS_RANDOM_H
#define __CXX_SYS_RANDOM_H
#include <stddef.h>

#ifdef __cplusplus
extern "C"
#endif
int	getentropy(void*, size_t);

#endif
