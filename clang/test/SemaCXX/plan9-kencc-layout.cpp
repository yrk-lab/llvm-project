// RUN: %clang_cc1 -triple x86_64-unknown-plan9-kencc -std=c++17 -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple aarch64-unknown-plan9-kencc -std=c++17 -fsyntax-only -verify %s
// The driver asks for this, for 6c's bit-fields.
// RUN: %clang_cc1 -triple x86_64-unknown-plan9-kencc -fms-layout-compatibility=microsoft -std=c++17 -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple aarch64-unknown-plan9-kencc -fms-layout-compatibility=microsoft -std=c++17 -fsyntax-only -verify %s

// In C++ only extern "C" structs have 6c's layout, which rounds every size up
// to 8 bytes; libc++'s string relies on the usual one.
extern "C" {
struct CSmall { char c; };
struct COuter { char c; struct { char d; } in; };
struct CBits { unsigned a : 3; };
}
struct Small { char c; };
struct Outer { char c; struct { char d; } in; };
struct Bits { unsigned char a : 1, b : 7; };
struct Mixed { char c; CSmall s; };

static_assert(sizeof(CSmall) == 8);
static_assert(sizeof(COuter) == 16);
static_assert(__builtin_offsetof(COuter, in) == 8);
static_assert(sizeof(CBits) == 8);
static_assert(sizeof(Small) == 1);
static_assert(sizeof(Outer) == 2);
static_assert(sizeof(Bits) == 1);
static_assert(sizeof(Mixed) == 16);

// 6l aligns nothing to more than 8 bytes.
struct alignas(64) Line { char c; }; // expected-warning {{requested alignment of 64 bytes is reduced to 8}}
static_assert(alignof(Line) == 8 && sizeof(Line) == 8);
alignas(16) char buf[32]; // expected-warning {{requested alignment of 16 bytes is reduced to 8}}
alignas(8) char fine[32];
typedef int Int16 __attribute__((aligned(16))); // expected-warning {{requested alignment of 16 bytes is reduced to 8}}
static_assert(alignof(Int16) == 8);
static_assert(alignof(__int128) == 8);
struct Wide { char c; __int128 n; };
static_assert(sizeof(Wide) == 24 && alignof(Wide) == 8);
