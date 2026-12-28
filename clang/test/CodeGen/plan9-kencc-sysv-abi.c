// RUN: %clang_cc1 -triple x86_64-unknown-plan9-kencc -emit-llvm -o - %s | FileCheck %s

// 6c's convention is the default; sysv_abi asks for System V's, which code
// called from assembly or a JIT expects.  A pair of words returns in two
// registers there, not through a pointer as 6c's struct results do.

typedef struct { void *a, *b; } Pair;

// CHECK: define{{.*}} void @plain(ptr {{.*}}sret(%struct.Pair)
Pair plain(void *a) { Pair p = { a, a }; return p; }

// CHECK: define{{.*}} x86_64_sysvcc { ptr, ptr } @sysv(ptr
__attribute__((sysv_abi)) Pair sysv(void *a) { Pair p = { a, a }; return p; }

__attribute__((sysv_abi)) long callee(long, long);
// CHECK: call x86_64_sysvcc i32 @callee(
long caller(long a) { return callee(a, 2); }
