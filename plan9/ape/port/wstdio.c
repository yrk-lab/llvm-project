/*
 * Wide character stdio.  Streams carry UTF-8 and have no orientation.
 * The formatted functions convert the format to UTF-8 and use the byte
 * functions, then convert the result back; %lc and %ls are not
 * understood there: the byte functions take their arguments as
 * bytes.
 */
#include <wchar.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

extern char *_wcstoutf(const wchar_t *);	/* port/wchar.c */
extern long _utftowcs(wchar_t *, const char *, size_t);

wint_t
fgetwc(FILE *f)
{
	char buf[MB_LEN_MAX];
	mbstate_t st;
	wchar_t wc;
	size_t r;
	int c, n;

	memset(&st, 0, sizeof st);
	for(n = 0; n < MB_LEN_MAX; ){
		c = getc(f);
		if(c == EOF){
			if(n > 0)
				errno = EILSEQ;
			return WEOF;
		}
		buf[n++] = c;
		r = mbrtowc(&wc, buf + n-1, 1, &st);
		if(r == (size_t)-2)
			continue;
		if(r == (size_t)-1)
			return WEOF;
		return wc;
	}
	errno = EILSEQ;
	return WEOF;
}

wint_t
getwc(FILE *f)
{
	return fgetwc(f);
}

wint_t
getwchar(void)
{
	return fgetwc(stdin);
}

wint_t
fputwc(wchar_t wc, FILE *f)
{
	char buf[MB_LEN_MAX];
	size_t n, i;

	n = wcrtomb(buf, wc, NULL);
	if(n == (size_t)-1)
		return WEOF;
	for(i = 0; i < n; i++)
		if(putc(buf[i] & 0xFF, f) == EOF)
			return WEOF;
	return wc;
}

wint_t
putwc(wchar_t wc, FILE *f)
{
	return fputwc(wc, f);
}

wint_t
putwchar(wchar_t wc)
{
	return fputwc(wc, stdout);
}

/* pushes the bytes back last first; stdio holds as many as it has room for */
wint_t
ungetwc(wint_t wc, FILE *f)
{
	char buf[MB_LEN_MAX];
	size_t n;

	if(wc == WEOF)
		return WEOF;
	n = wcrtomb(buf, wc, NULL);
	if(n == (size_t)-1)
		return WEOF;
	while(n > 0)
		if(ungetc(buf[--n] & 0xFF, f) == EOF)
			return WEOF;
	return wc;
}

wchar_t *
fgetws(wchar_t *s, int n, FILE *f)
{
	int i;
	wint_t c;

	if(n <= 0)
		return NULL;
	for(i = 0; i < n-1; ){
		c = fgetwc(f);
		if(c == WEOF){
			if(i == 0 || ferror(f))
				return NULL;
			break;
		}
		s[i++] = c;
		if(c == '\n')
			break;
	}
	s[i] = 0;
	return s;
}

int
fputws(const wchar_t *s, FILE *f)
{
	for(; *s; s++)
		if(fputwc(*s, f) == WEOF)
			return -1;
	return 0;
}

int
fwide(FILE *f, int mode)
{
	return mode;
}

int
vswprintf(wchar_t *w, size_t n, const wchar_t *fmt, va_list ap)
{
	char *f, *buf;
	int len;
	long r;
	size_t size;

	f = _wcstoutf(fmt);
	if(f == NULL)
		return -1;
	size = n*MB_LEN_MAX + 1;
	buf = malloc(size);
	if(buf == NULL){
		free(f);
		return -1;
	}
	len = vsnprintf(buf, size, f, ap);
	r = -1;
	if(len >= 0 && (size_t)len < size)
		r = _utftowcs(w, buf, n);
	free(f);
	free(buf);
	if(r < 0){
		/* did not fit: C says -1, and leaves w unterminated */
		errno = EOVERFLOW;
		return -1;
	}
	return r;
}

int
swprintf(wchar_t *w, size_t n, const wchar_t *fmt, ...)
{
	va_list ap;
	int r;

	va_start(ap, fmt);
	r = vswprintf(w, n, fmt, ap);
	va_end(ap);
	return r;
}

int
vfwprintf(FILE *fp, const wchar_t *fmt, va_list ap)
{
	char *f;
	int r;

	f = _wcstoutf(fmt);
	if(f == NULL)
		return -1;
	r = vfprintf(fp, f, ap);
	free(f);
	return r;
}

int
fwprintf(FILE *fp, const wchar_t *fmt, ...)
{
	va_list ap;
	int r;

	va_start(ap, fmt);
	r = vfwprintf(fp, fmt, ap);
	va_end(ap);
	return r;
}

int
vwprintf(const wchar_t *fmt, va_list ap)
{
	return vfwprintf(stdout, fmt, ap);
}

int
wprintf(const wchar_t *fmt, ...)
{
	va_list ap;
	int r;

	va_start(ap, fmt);
	r = vfwprintf(stdout, fmt, ap);
	va_end(ap);
	return r;
}

int
vswscanf(const wchar_t *s, const wchar_t *fmt, va_list ap)
{
	char *f, *in;
	int r;

	f = _wcstoutf(fmt);
	in = _wcstoutf(s);
	r = EOF;
	if(f != NULL && in != NULL)
		r = vsscanf(in, f, ap);
	free(f);
	free(in);
	return r;
}

int
swscanf(const wchar_t *s, const wchar_t *fmt, ...)
{
	va_list ap;
	int r;

	va_start(ap, fmt);
	r = vswscanf(s, fmt, ap);
	va_end(ap);
	return r;
}

int
vfwscanf(FILE *fp, const wchar_t *fmt, va_list ap)
{
	char *f;
	int r;

	f = _wcstoutf(fmt);
	if(f == NULL)
		return EOF;
	r = vfscanf(fp, f, ap);
	free(f);
	return r;
}

int
fwscanf(FILE *fp, const wchar_t *fmt, ...)
{
	va_list ap;
	int r;

	va_start(ap, fmt);
	r = vfwscanf(fp, fmt, ap);
	va_end(ap);
	return r;
}

int
vwscanf(const wchar_t *fmt, va_list ap)
{
	return vfwscanf(stdin, fmt, ap);
}

int
wscanf(const wchar_t *fmt, ...)
{
	va_list ap;
	int r;

	va_start(ap, fmt);
	r = vfwscanf(stdin, fmt, ap);
	va_end(ap);
	return r;
}
