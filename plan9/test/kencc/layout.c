/*
 * Sizes and offsets.  Built by 6c and by clang, the output must be the
 * same.
 */
#include <u.h>
#include <libc.h>

typedef struct C1 C1;
typedef struct C3 C3;
typedef struct I3 I3;
typedef struct Bits Bits;
typedef struct Mixed Mixed;
typedef struct Pk Pk;
typedef struct Out Out;
typedef union Un Un;
typedef struct Nest Nest;

struct C1 { char c; };
struct C3 { char c[3]; };
struct I3 { int a[3]; };
struct Bits { char c; int a:3, b:7; uint d:20; int e:15; char f; };
struct Mixed { char a; short b; char c; long d; char e; vlong f; float g; };
union Un { char c[9]; int i; };
struct Nest { char a; C1 b; char c; I3 d[2]; short e; Un f; int g; };

#pragma pack on
struct Pk { char a; int b; C1 c; vlong d; char e; };
#pragma pack off
struct Out { char a; Pk p; char b; };

enum { Int, Day = (vlong)24*3600, Next, Small = 7, Uns = 1U };
typedef enum { Neg0, Neg1 } Plain;
typedef struct En En;
struct En { char a; enum { Big = 1LL } b; char c; Plain d; char e; };

#define O(T, m)	((int)(uintptr)&((T*)0)->m)

void
main(void)
{
	Bits b;
	uchar *p;
	int i;

	print("%d %d %d %d %d %d %d %d %d\n", (int)sizeof(C1), (int)sizeof(C3),
		(int)sizeof(I3), (int)sizeof(Bits), (int)sizeof(Mixed),
		(int)sizeof(Un), (int)sizeof(Nest), (int)sizeof(Pk),
		(int)sizeof(Out));
	print("%d %d %d %d %d %d\n", O(Mixed, b), O(Mixed, c), O(Mixed, d),
		O(Mixed, e), O(Mixed, f), O(Mixed, g));
	print("%d %d %d %d %d %d\n", O(Nest, b), O(Nest, c), O(Nest, d),
		O(Nest, e), O(Nest, f), O(Nest, g));
	print("%d %d %d %d %d %d %d\n", O(Pk, b), O(Pk, c), O(Pk, d), O(Pk, e),
		O(Out, p), O(Out, b), O(Bits, f));
	print("%d %d %d %d %d\n", (int)sizeof(Int), (int)sizeof(Day),
		(int)sizeof(Next), (int)sizeof(Small), (int)sizeof(Uns));
	print("%lld %d %d\n", 2440588*Day, Uns-2 > 0, (Plain)-1 < 0);
	print("%d %d %d %d %d\n", (int)sizeof(En), (int)sizeof(Plain),
		O(En, c), O(En, d), O(En, e));
	memset(&b, 0, sizeof b);
	b.c = 1;
	b.a = 3;
	b.b = 5;
	b.d = 0x12345;
	b.e = -2;
	b.f = 9;
	p = (uchar*)&b;
	for(i = 0; i < sizeof b; i++)
		print("%.2ux", p[i]);
	print(" %d %d %ud %d\n", b.a, b.b, b.d, b.e);
	exits(nil);
}
