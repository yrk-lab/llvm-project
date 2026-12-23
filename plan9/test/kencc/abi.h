/*
 * The two halves of the calling convention test.  Each is compiled by
 * 6c and by clang, and linked in every combination.
 */
typedef struct S1 S1;
typedef struct S3 S3;
typedef struct S8 S8;
typedef struct S16 S16;
typedef struct S28 S28;
typedef struct Mix Mix;
typedef struct Sub Sub;
typedef union U U;

struct S1 { char c; };
struct S3 { char c[3]; };
struct S8 { int a, b; };
struct S16 { vlong a; double d; };
struct S28 { int a[7]; };
struct Mix { uchar c; short s; float f; double d; char *p; long l; };
struct Sub { int before; S8; int after; };
union U { double d; uvlong v; };

int	ichar(char, short, int, vlong);
int	iuchar(uchar, ushort, uint, uvlong);
schar	retschar(int);
uchar	retuchar(int);
short	retshort(int);
ushort	retushort(int);
vlong	vfirst(vlong, int);
char*	pfirst(char*, int);
double	dfirst(double, int, float);
float	ffirst(float, float);
double	many(int, double, char, float, vlong, short, double, char*);
int	s1(S1, int);
int	s3(S3, int);
int	s8(S8, S8);
double	s16(int, S16, int);
int	s28(S28, int);
double	mix(Mix, Mix*);
int	sub(Sub);
double	un(U, U);
S1	rets1(int);
S8	rets8(int, int);
S16	rets16(vlong, double);
S28	rets28(S28, int);
Mix	retmix(int, double);
int	sum(int, ...);
double	dsum(char*, ...);
int	callback(int (*)(int, double), int);

extern	int	shared;
extern	char	*table[];
extern	int	(*fns[])(int);
int	tentative;
