// REQUIRES: aarch64-registered-target
// RUN: %clang_cc1 -triple aarch64-unknown-plan9-kencc -emit-llvm -o - %s | FileCheck %s

// 7c's convention is the default; pcs("aapcs") asks for ARM's, which code
// called from assembly or a JIT expects.

typedef struct { void *a, *b; } Pair;

// CHECK: define{{.*}} void @plain(ptr {{.*}}sret(%struct.Pair)
Pair plain(void *a) { Pair p = { a, a }; return p; }

// CHECK: define{{.*}} arm_aapcscc [2 x i64] @aapcs(ptr
__attribute__((pcs("aapcs"))) Pair aapcs(void *a) { Pair p = { a, a }; return p; }

__attribute__((pcs("aapcs"))) long callee(long, long);
// CHECK: call arm_aapcscc i32 @callee(
long caller(long a) { return callee(a, 2); }
