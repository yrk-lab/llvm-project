/*
 * ISO C locale.h: only the "C" locale, which "" also names.
 */
#include <u.h>
#include <libc.h>

typedef struct Lconv Lconv;

/* struct lconv of include/locale.h */
struct Lconv
{
	char	*decimal_point;
	char	*thousands_sep;
	char	*grouping;
	char	*int_curr_symbol;
	char	*currency_symbol;
	char	*mon_decimal_point;
	char	*mon_thousands_sep;
	char	*mon_grouping;
	char	*positive_sign;
	char	*negative_sign;
	char	int_frac_digits;
	char	frac_digits;
	char	p_cs_precedes;
	char	p_sep_by_space;
	char	n_cs_precedes;
	char	n_sep_by_space;
	char	p_sign_posn;
	char	n_sign_posn;
	char	int_p_cs_precedes;
	char	int_p_sep_by_space;
	char	int_n_cs_precedes;
	char	int_n_sep_by_space;
	char	int_p_sign_posn;
	char	int_n_sign_posn;
};

enum
{
	CHARMAX	= 127,		/* CHAR_MAX: not available */
	LCALL	= 0,		/* LC_ALL */
	LCTIME	= 5,		/* LC_TIME, the last */
};

static Lconv lconv = {
	".", "", "",
	"", "", "",
	"", "", "",
	"",
	CHARMAX, CHARMAX, CHARMAX, CHARMAX,
	CHARMAX, CHARMAX, CHARMAX, CHARMAX,
	CHARMAX, CHARMAX, CHARMAX,
	CHARMAX, CHARMAX, CHARMAX,
};

char*
setlocale(int cat, char *name)
{
	if(cat < LCALL || cat > LCTIME)
		return nil;
	if(name == nil || *name == 0 || strcmp(name, "C") == 0 || strcmp(name, "POSIX") == 0)
		return "C";
	return nil;
}

Lconv*
localeconv(void)
{
	return &lconv;
}
