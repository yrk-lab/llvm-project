/* ISO C uchar.h: mbstate_t and the UTF-16/32 conversions (rt/) */
#ifndef __CXX_UCHAR_H
#define __CXX_UCHAR_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
	int	n;		/* bytes held */
	char	b[4];		/* UTFmax */
} mbstate_t;

size_t	mbrtoc16(char16_t*, const char*, size_t, mbstate_t*);
size_t	c16rtomb(char*, char16_t, mbstate_t*);
size_t	mbrtoc32(char32_t*, const char*, size_t, mbstate_t*);
size_t	c32rtomb(char*, char32_t, mbstate_t*);
#ifdef __cplusplus
}
#endif

#endif
