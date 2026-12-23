// RUN: %clang_cc1 -triple x86_64-unknown-plan9-kencc -fplan9-extensions -emit-llvm -o - %s | FileCheck %s

// As in Plan 9 C, a pointer to a struct passes for one to its unnamed member:
// libbio's functions want a Biobufhdr*, and programs have a Biobuf*.
extern "C" {
typedef struct Hdr Hdr;
typedef struct Buf Buf;
typedef struct Late Late;
typedef struct Deep Deep;
struct Hdr { int n; };
struct Buf { Hdr; char b[8]; };
struct Late { long long first; Hdr; };
struct Deep { long long first; Late; };
int get(Hdr *);
int cget(const Hdr *);
}

// CHECK-LABEL: define {{.*}}first
// CHECK: getelementptr inbounds nuw %struct.Buf, ptr %{{.*}}, i32 0, i32 0
// CHECK: call {{.*}}@get(
int first(Buf *b) { return get(b); }

// CHECK-LABEL: define {{.*}}later
// CHECK: getelementptr inbounds nuw %struct.Late, ptr %{{.*}}, i32 0, i32 1
// CHECK: call {{.*}}@get(
int later(Late *b) { return get(b); }

// CHECK-LABEL: define {{.*}}deep
// CHECK: getelementptr inbounds nuw %struct.Deep, ptr %{{.*}}, i32 0, i32 1
// CHECK: getelementptr inbounds nuw %struct.Late, ptr %{{.*}}, i32 0, i32 1
// CHECK: call {{.*}}@cget(
int deep(const Deep *b) { return cget(b); }

// Members of the unnamed one are the struct's own; the exact type is a better
// match than the member's.
int over(Hdr *);
int over(Buf *);
// CHECK-LABEL: define {{.*}}member
// CHECK: call {{.*}}@_Z4overP3Buf(
int member(Buf *b) { return b->n + over(b); }

// 6l aligns data to 8 bytes at most.
// CHECK-LABEL: define {{.*}}wide
// CHECK: load i128, ptr %{{.*}}, align 8
__int128 wide(__int128 *p) { return *p; }
