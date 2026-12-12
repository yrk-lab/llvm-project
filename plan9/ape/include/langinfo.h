#ifndef __LANGINFO_H
#define __LANGINFO_H
/* not in APE: added for clang (port/locale.c); the C locale only */

#include <locale.h>

typedef int nl_item;

#define CODESET		0
#define RADIXCHAR	1
#define THOUSEP		2
#define D_T_FMT		3
#define D_FMT		4
#define T_FMT		5
#define T_FMT_AMPM	6
#define AM_STR		7
#define PM_STR		8
#define YESEXPR		9
#define NOEXPR		10

#ifdef __cplusplus
extern "C" {
#endif

extern char *nl_langinfo(nl_item);
extern char *nl_langinfo_l(nl_item, locale_t);

#ifdef __cplusplus
}
#endif

#endif /* __LANGINFO_H */
