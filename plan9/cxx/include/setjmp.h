#ifndef __CXX_SETJMP_H
#define __CXX_SETJMP_H
typedef __UINTPTR_TYPE__	jmp_buf[2];	/* as in u.h: sp and pc */

#ifdef __cplusplus
extern "C" {
#endif
int	setjmp(jmp_buf);
void	longjmp(jmp_buf, int);
#ifdef __cplusplus
}
#endif

#endif
