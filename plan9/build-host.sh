#!/bin/sh
# Build this tree's clang, ld.lld, llvm-ar and what goes with them on
# Linux, for the other build scripts here:
#
#	plan9/build-host.sh builddir
#
# The programs are in builddir/bin.  With ccache on the path,
# CMAKE_C_COMPILER_LAUNCHER=ccache and CMAKE_CXX_COMPILER_LAUNCHER=ccache
# in the environment make later builds short.
set -e
build=$1
src=$(cd "$(dirname "$0")/.." && pwd)

cmake -G Ninja -S "$src/llvm" -B "$build" -Wno-dev \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
	-DLLVM_USE_LINKER=lld \
	-DLLVM_ENABLE_PROJECTS="clang;lld" \
	-DLLVM_TARGETS_TO_BUILD="X86;AArch64" \
	-DLLVM_INCLUDE_TESTS=OFF -DLLVM_INCLUDE_EXAMPLES=OFF \
	-DLLVM_INCLUDE_BENCHMARKS=OFF \
	-DLLVM_ENABLE_ZLIB=OFF -DLLVM_ENABLE_ZSTD=OFF \
	-DLLVM_ENABLE_LIBXML2=OFF -DLLVM_ENABLE_TERMINFO=OFF \
	-DLLVM_APPEND_VC_REV=OFF \
	-DCLANG_ENABLE_STATIC_ANALYZER=OFF
ninja -C "$build" ${jobs:+-j $jobs} clang lld llvm-ar llvm-ranlib llvm-nm \
	llvm-tblgen clang-tblgen
cc -O2 -w -o "$build/bin/elf2aout" "$src/plan9/elf2aout/elf2aout.c"
cc -O2 -w -o "$build/bin/elf2obj" "$src/plan9/elf2obj/elf2obj.c"
