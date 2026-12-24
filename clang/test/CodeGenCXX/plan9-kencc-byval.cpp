// RUN: %clang_cc1 -triple x86_64-unknown-plan9-kencc -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple aarch64-unknown-plan9-kencc -emit-llvm -o - %s | FileCheck %s

// A struct is copied into the argument area, as 6c and 7c do, but a class with a
// copy constructor or a destructor is passed by address, as C++ has to.

struct Plain { void *p; int n; };
struct Copied { void *p; Copied(const Copied &); };
struct Destroyed { void *p; ~Destroyed(); };
struct [[clang::trivial_abi]] Trivial { void *p; ~Trivial(); };

// CHECK: define{{.*}} void @_Z5plain5Plain(ptr noundef byval(%struct.Plain) align 8 %
void plain(Plain) {}
// CHECK: define{{.*}} void @_Z6copied6Copied(ptr {{[^%]*}}%
// CHECK-NOT: byval
void copied(Copied) {}
// CHECK: define{{.*}} void @_Z9destroyed9Destroyed(ptr {{[^%]*}}%
void destroyed(Destroyed) {}
// CHECK: define{{.*}} void @_Z7trivial7Trivial(ptr noundef byval(%struct.Trivial) align 8 %
void trivial(Trivial) {}

// CHECK: define{{.*}} void @_Z4makePv(ptr {{.*}}sret(%struct.Copied)
Copied make(void *p) { return *static_cast<Copied *>(p); }
