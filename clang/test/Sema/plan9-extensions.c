// RUN: %clang_cc1 -fsyntax-only -verify -fplan9-extensions -Wno-microsoft-anon-tag %s

typedef struct Lock { int key; } Lock;
typedef struct Head { char *name; int ref; } Head;
typedef struct Mid { int before; Head; } Mid;
typedef struct Obj {
  int id;
  Lock;
  Mid;
  int ref; // hides Head's
} Obj;
typedef struct Other { int x; } Other;

void lock(Lock *);
void head(Head);
void other(Other *); // expected-note {{passing argument to parameter here}}

void f(Obj *o) {
  Head *h = o;
  lock(o);
  head(*o);
  _Static_assert(__builtin_types_compatible_p(__typeof__(o->Lock), Lock), "");
  _Static_assert(__builtin_types_compatible_p(__typeof__(o->Head), Head), "");
  h->ref = o->ref + o->Head.ref;
  other(o); // expected-error {{incompatible pointer types passing 'Obj *'}}
}

enum { Int, Day = 24LL * 3600, Next, Small = 7 };
_Static_assert(sizeof(Int) == sizeof(int), "");
_Static_assert(sizeof(Day) == sizeof(long long), "");
_Static_assert(sizeof(Next) == sizeof(long long), "");
_Static_assert(sizeof(Small) == sizeof(int), "");

typedef enum { A, B } Plain;
_Static_assert((Plain)-1 < 0, "");

Other init = {.x 3};
_Static_assert(sizeof("\x7fELF") == 5, "");

void perror(char *);
void perror(const char *);
int apply(int (*)(const void *, const void *));
int apply(int (*)(void *, void *));
