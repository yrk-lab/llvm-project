/*
 * The ISO C string.h functions that libc lacks; the rest are
 * libc's.  Only the "C" locale exists, so collation is strcmp.
 */
#include <u.h>
#include <libc.h>

typedef struct Errstr Errstr;

struct Errstr
{
	int	n;
	char	*s;
};

/* the values in include/errno.h */
static Errstr errstrs[] = {
	0,	"no error",
	1,	"operation not permitted",
	2,	"no such file or directory",
	3,	"no such process",
	4,	"interrupted",
	5,	"i/o error",
	6,	"no such device or address",
	7,	"argument list too long",
	8,	"exec format error",
	9,	"bad file descriptor",
	10,	"no child processes",
	11,	"resource temporarily unavailable",
	12,	"not enough memory",
	13,	"permission denied",
	14,	"bad address",
	16,	"device or resource busy",
	17,	"file exists",
	18,	"cross-device link",
	19,	"no such device",
	20,	"not a directory",
	21,	"is a directory",
	22,	"invalid argument",
	23,	"too many open files in system",
	24,	"too many open files",
	25,	"inappropriate i/o control operation",
	26,	"text file busy",
	27,	"file too large",
	28,	"no space left on device",
	29,	"invalid seek",
	30,	"read-only file system",
	31,	"too many links",
	32,	"broken pipe",
	33,	"argument out of domain",
	34,	"result out of range",
	35,	"resource deadlock would occur",
	36,	"file name too long",
	37,	"no locks available",
	38,	"function not implemented",
	39,	"directory not empty",
	40,	"too many symbolic links",
	42,	"no message of desired type",
	43,	"identifier removed",
	60,	"not a stream",
	61,	"no data available",
	62,	"timer expired",
	63,	"out of streams resources",
	67,	"link has been severed",
	71,	"protocol error",
	74,	"bad message",
	75,	"value too large for data type",
	84,	"illegal byte sequence",
	88,	"not a socket",
	89,	"destination address required",
	90,	"message too long",
	91,	"wrong protocol type for socket",
	92,	"protocol not available",
	93,	"protocol not supported",
	95,	"operation not supported",
	97,	"address family not supported",
	98,	"address in use",
	99,	"address not available",
	100,	"network is down",
	101,	"network unreachable",
	102,	"connection reset by network",
	103,	"connection aborted",
	104,	"connection reset",
	105,	"no buffer space available",
	106,	"already connected",
	107,	"not connected",
	110,	"connection timed out",
	111,	"connection refused",
	113,	"host unreachable",
	114,	"connection already in progress",
	115,	"operation in progress",
	125,	"operation canceled",
	130,	"owner died",
	131,	"state not recoverable",
};

char*
strerror(int n)
{
	static char buf[32];
	int i;

	for(i = 0; i < nelem(errstrs); i++)
		if(errstrs[i].n == n)
			return errstrs[i].s;
	snprint(buf, sizeof buf, "unknown error %d", n);
	return buf;
}

/* POSIX's: strerror into buf, for threads */
int
strerror_r(int n, char *buf, usize len)
{
	int i;

	if(len == 0)
		return 34;	/* ERANGE */
	for(i = 0; i < nelem(errstrs); i++)
		if(errstrs[i].n == n){
			strecpy(buf, buf+len, errstrs[i].s);
			return 0;
		}
	snprint(buf, len, "unknown error %d", n);	/* not strerror's buffer: another thread's */
	return 0;
}

int
strcoll(char *a, char *b)
{
	return strcmp(a, b);
}

usize
strxfrm(char *d, char *s, usize n)
{
	usize len;

	len = strlen(s);
	if(len < n)
		memmove(d, s, len+1);
	return len;
}
