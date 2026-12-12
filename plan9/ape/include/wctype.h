#ifndef __WCTYPE_H
#define __WCTYPE_H
#pragma lib "/$M/lib/ape/libap.a"

/*
 * Classes of Unicode code points, port/wctype.c.  ASCII and Latin-1
 * are classed exactly; above them letters of the common alphabetic
 * blocks are letters, with case for Latin, Greek and Cyrillic, and the
 * rest of the printable planes count as graphic.
 */
#include <wchar.h>

typedef int wctype_t;
typedef int wctrans_t;

#ifdef __cplusplus
extern "C" {
#endif

extern int iswalnum(wint_t);
extern int iswalpha(wint_t);
extern int iswblank(wint_t);
extern int iswcntrl(wint_t);
extern int iswdigit(wint_t);
extern int iswgraph(wint_t);
extern int iswlower(wint_t);
extern int iswprint(wint_t);
extern int iswpunct(wint_t);
extern int iswspace(wint_t);
extern int iswupper(wint_t);
extern int iswxdigit(wint_t);
extern wctype_t wctype(const char *);
extern int iswctype(wint_t, wctype_t);
extern wint_t towlower(wint_t);
extern wint_t towupper(wint_t);
extern wctrans_t wctrans(const char *);
extern wint_t towctrans(wint_t, wctrans_t);

#ifdef _POSIX_SOURCE
extern int iswalnum_l(wint_t, locale_t);
extern int iswalpha_l(wint_t, locale_t);
extern int iswblank_l(wint_t, locale_t);
extern int iswcntrl_l(wint_t, locale_t);
extern int iswdigit_l(wint_t, locale_t);
extern int iswgraph_l(wint_t, locale_t);
extern int iswlower_l(wint_t, locale_t);
extern int iswprint_l(wint_t, locale_t);
extern int iswpunct_l(wint_t, locale_t);
extern int iswspace_l(wint_t, locale_t);
extern int iswupper_l(wint_t, locale_t);
extern int iswxdigit_l(wint_t, locale_t);
extern int iswctype_l(wint_t, wctype_t, locale_t);
extern wint_t towlower_l(wint_t, locale_t);
extern wint_t towupper_l(wint_t, locale_t);
#endif

#ifdef __cplusplus
}
#endif

#endif
