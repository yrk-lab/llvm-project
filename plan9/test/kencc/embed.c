/*
 * Unnamed structure members, as Plan 9 C has them.  Prints embed ok.
 */
#include <u.h>
#include <libc.h>

typedef struct Point3 Point3;
typedef struct Head Head;
typedef struct Mid Mid;
typedef struct Obj Obj;

struct Point3 { int x, y, z; };
struct Head { char *name; int ref; };
struct Mid { int before; Point3; char tag; };
struct Obj {
	int	id;
	Head;
	Mid;
	Lock;
	int	ref;		/* hides Head's */
	union { int u; float f; };
};

static int	bad;

static void
T(int n, int ok)
{
	if(!ok){
		print("test %d failed\n", n);
		bad++;
	}
}

static int	sum(Point3 *p) { return p->x + p->y + p->z; }
static int	sumval(Point3 p) { return p.x + p.y + p.z; }
static Point3*	point(Obj *o) { return o; }

void
main(void)
{
	Obj o, *op;
	Point3 p, *pp;
	Head *h;

	memset(&o, 0, sizeof o);
	op = &o;
	o.x = 1;
	op->y = 2;
	o.z = 3;
	o.tag = 't';
	o.ref = 5;
	op->Head.ref = 6;
	o.name = "obj";
	o.u = 7;
	T(1, sum(&o) == 6);		/* through Mid */
	T(2, sum(op) == 6);
	T(3, sumval(o) == 6);
	pp = op;
	T(4, pp == &o.Point3 && pp->z == 3);
	T(5, point(&o) == &op->Mid.Point3);
	h = &o;
	T(6, h->ref == 6 && o.ref == 5 && strcmp(h->name, "obj") == 0);
	p = o;
	T(7, p.y == 2);
	lock(&o);
	T(8, canlock(&o.Lock) == 0);
	unlock(op);
	T(9, canlock(op) == 1);
	T(10, "\x7fELF"[1] == 'E');
	if(bad)
		exits("failed");
	print("embed ok\n");
	exits(nil);
}
