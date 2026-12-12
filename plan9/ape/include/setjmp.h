#ifndef __SETJMP_H
#define __SETJMP_H
#pragma lib "/$M/lib/ape/libap.a"

/* room for sp, pc and the callee-saved registers of a 64-bit machine */
typedef long long jmp_buf[8];
#ifdef _POSIX_SOURCE
typedef long long sigjmp_buf[10];	/* savemask, blocked set, jmp_buf */
#endif

#ifdef __cplusplus
extern "C" {
#endif

extern int setjmp(jmp_buf);
extern void longjmp(jmp_buf, int);

#ifdef _POSIX_SOURCE
extern int sigsetjmp(sigjmp_buf, int);
extern void siglongjmp(sigjmp_buf, int);
#endif

#ifdef __cplusplus
}
#endif

#endif /* __SETJMP_H */
