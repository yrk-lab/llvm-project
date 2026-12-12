#ifndef __SYS_RANDOM_H
#define __SYS_RANDOM_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* port/posix.c: from /dev/random, at most 256 bytes */
extern int getentropy(void *, size_t);

#ifdef __cplusplus
}
#endif

#endif
