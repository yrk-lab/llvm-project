// The system's C headers are extern "C" to C++ in Plan 9's kencc environment:
// once, however they include each other, and no further than their end.

// RUN: %clang_cc1 -triple x86_64-unknown-plan9-kencc -E \
// RUN:   -internal-externc-isystem %S/Inputs/plan9-extern-c %s \
// RUN:   | FileCheck --check-prefix=PP %s
// RUN: %clang_cc1 -triple x86_64-unknown-plan9-kencc -emit-llvm -o - \
// RUN:   -internal-externc-isystem %S/Inputs/plan9-extern-c %s \
// RUN:   | FileCheck --check-prefix=IR %s
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -E \
// RUN:   -internal-externc-isystem %S/Inputs/plan9-extern-c %s \
// RUN:   | FileCheck --check-prefix=OTHER %s
// RUN: %clang_cc1 -x c -triple x86_64-unknown-plan9-kencc -E \
// RUN:   -internal-externc-isystem %S/Inputs/plan9-extern-c %s \
// RUN:   | FileCheck --check-prefix=OTHER %s

// PP:     extern "C" {
// PP:     int outer9(void);
// PP-NOT: extern "C"
// PP:     int inner9(void);
// PP-NOT: }{{$}}
// PP:     int after9(void);
// PP:     }
// PP:     int cxx9(void);
// OTHER-NOT: extern "C"
#include <outer9.h>
int cxx9(void);

#ifdef __cplusplus
// The headers' structs are 6c's: rounded up to 8 bytes.
static_assert(sizeof(Three9) == 8);
#endif

int use9(void) { return outer9() + inner9() + after9() + cxx9(); }
// IR-DAG: declare {{.*}}@outer9(
// IR-DAG: declare {{.*}}@inner9(
// IR-DAG: declare {{.*}}@after9(
// IR-DAG: declare {{.*}}@_Z4cxx9v(
