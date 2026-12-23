// RUN: %clang_cc1 -triple x86_64-unknown-plan9-kencc -fplan9-extensions -std=c++17 -fsyntax-only -verify %s

// Unnamed members are for what is extern "C"; elsewhere this is C++.
extern "C" {
typedef struct Hdr Hdr;
struct Hdr { int n; };
struct Buf { Hdr; char c; }; // expected-warning {{anonymous structs are a Microsoft extension}}
int get(Hdr *); // expected-note 2 {{candidate function not viable}}
}
struct Fwd; // expected-note {{is not defined}}
struct Named { Hdr h; };
struct Not {
  Hdr; // expected-warning {{declaration does not declare anything}}
  char c;
};

static_assert(sizeof(Buf) == 16 && __builtin_offsetof(Buf, c) == 8);
static_assert(sizeof(Not) == 1);
int a(Buf *p) { return get(p) + p->n; }
int b(Named *p) { return get(p); } // expected-error {{no matching function for call to 'get'}}
int c(Not *p) { return get(p); } // expected-error {{no matching function for call to 'get'}}
Hdr *d(Fwd *p) { return p; } // expected-error {{cannot initialize return object}}
