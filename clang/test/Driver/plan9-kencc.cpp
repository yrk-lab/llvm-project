// The kencc environment: objects that mix with those of Plan 9's own
// compilers.

// RUN: %clangxx -### --target=x86_64-unknown-plan9-kencc --sysroot=/root9 \
// RUN:   -c %s 2>&1 | FileCheck --check-prefixes=CC1,CXX %s
// RUN: %clang -### --target=x86_64-unknown-plan9-kencc --sysroot=/root9 \
// RUN:   -x c -c %s 2>&1 | FileCheck --check-prefixes=CC1,C %s

// 6l has no aliases, so no constructor may be one of another.
// CC1:     "-cc1"
// CC1-NOT: "-mconstructor-aliases"
// It is not GCC to the system's headers.
// CC1-NOT: "-fgnuc-version
// libc++ and its C headers come before the system's, which are C's.
// CXX:      "-internal-isystem" "/root9{{/|\\\\}}amd64/include/clang/kencc-c++/v1"
// CXX-SAME: "-internal-isystem" "/root9{{/|\\\\}}sys/include/clang/kencc-c++/v1"
// CXX-SAME: "-internal-isystem" "/root9{{/|\\\\}}sys/include/clang/kencc-c++/c"
// C-NOT:    kencc-c++
// CC1-SAME: "-internal-externc-isystem" "/root9{{/|\\\\}}sys/include/clang/kencc"
// CC1-SAME: "-internal-externc-isystem" "/root9{{/|\\\\}}amd64/include"
// CC1-SAME: "-internal-externc-isystem" "/root9{{/|\\\\}}sys/include"
// There are no unwind tables, so exceptions are setjmp's.
// CC1-NOT:  "-funwind-tables
// C-NOT:    "-fcxx-exceptions"
// CXX-SAME: "-fcxx-exceptions" "-fexceptions" "-exception-model=sjlj"
// CC1:     elf2obj

// C++ links with c++l, which collects the constructors; C with 6l.
// RUN: touch %t.6
// RUN: %clangxx -### --target=x86_64-unknown-plan9-kencc %t.6 -o prog 2>&1 \
// RUN:   | FileCheck --check-prefix=LINKCXX %s
// RUN: %clangxx -### --target=x86_64-unknown-plan9-kencc -nostdlib++ %t.6 2>&1 \
// RUN:   | FileCheck --check-prefix=LINKC %s
// RUN: %clang -### --target=x86_64-unknown-plan9-kencc %t.6 2>&1 \
// RUN:   | FileCheck --check-prefix=LINKC %s
// LINKCXX: c++l" "-o" "prog" "{{.*}}.6"
// LINKC:   6l"

// On arm64 it is 7c and 7l, whose char is signed too, and there is no kernel
// code model.
// RUN: %clangxx -### --target=aarch64-unknown-plan9-kencc --sysroot=/root9 \
// RUN:   -c %s 2>&1 | FileCheck --check-prefix=ARM64 %s
// ARM64:      "-cc1"
// ARM64-NOT:  "-mcmodel=kernel"
// ARM64-NOT:  "-fno-signed-char"
// ARM64:      "-internal-isystem" "/root9{{/|\\\\}}arm64/include/clang/kencc-c++/v1"
// ARM64:      "-internal-externc-isystem" "/root9{{/|\\\\}}arm64/include"
// ARM64:      "-exception-model=sjlj"
// ARM64:      elf2obj"{{.*}} "{{[^"]*}}.7"
// RUN: touch %t.7
// RUN: %clang -### --target=aarch64-unknown-plan9-kencc %t.7 2>&1 \
// RUN:   | FileCheck --check-prefix=LINK7 %s
// LINK7: 7l"
