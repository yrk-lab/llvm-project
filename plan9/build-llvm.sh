#!/bin/sh
# Cross build clang, ld.lld and the binutils for Plan 9 with this
# tree's clang (APE, libc++ and libc++abi installed in the sysroot):
#
#	plan9/build-llvm.sh root bindir builddir [objtype]
#
# root: the 9front tree (sysroot); bindir: the host build's bin, with
# clang, ld.lld, llvm-ar, llvm-tblgen, clang-tblgen and elf2aout;
# builddir: where to build.  ninja's output is a.out(6) files in
# builddir/bin.  tools in the environment names other ones to build.
#
# No threads (LLVM_ENABLE_THREADS=OFF): APE's pthreads cannot start
# one.  No zlib, zstd, libxml2 or terminfo.  Plugins and dynamic
# loading are off: Plan 9 has no shared libraries.
#
# clang looks for its own headers (stddef.h, the intrinsics) in
# /$objtype/lib/clang/<major version>, next to APE and libc++, not
# relative to where the binary is: on Plan 9 it runs as /bin/clang,
# a union of directories.  Install them there from the host build's
# lib/clang/<version>/include.
set -e
root=$1
bin=$2
build=$3
objtype=${4:-amd64}
src=$(cd "$(dirname "$0")/.." && pwd)
major=$(sed -n 's/^ *set(LLVM_VERSION_MAJOR \([0-9]*\)).*/\1/p' \
	"$src/cmake/Modules/LLVMVersion.cmake")

case $objtype in
amd64)	targets="X86;AArch64" ;;
arm64)	targets=AArch64 ;;
esac

cmake -G Ninja -S "$src/llvm" -B "$build" \
	-DCMAKE_TOOLCHAIN_FILE="$src/plan9/cmake/plan9-$objtype.cmake" \
	-DPLAN9_ROOT="$root" -DPLAN9_BIN="$bin" \
	-DCMAKE_BUILD_TYPE=Release \
	-DLLVM_ENABLE_PROJECTS="clang;lld" \
	-DLLVM_TARGETS_TO_BUILD="$targets" \
	-DLLVM_DEFAULT_TARGET_TRIPLE=x86_64-unknown-plan9 \
	-DLLVM_HOST_TRIPLE=x86_64-unknown-plan9 \
	-DLLVM_NATIVE_TOOL_DIR="$bin" \
	-DLLVM_TABLEGEN="$bin/llvm-tblgen" \
	-DCLANG_TABLEGEN="$bin/clang-tblgen" \
	-DCLANG_RESOURCE_DIR="/$objtype/lib/clang/$major" \
	-DLLVM_ENABLE_THREADS=OFF -DLLVM_APPEND_VC_REV=OFF \
	-DLLVM_ENABLE_ZLIB=OFF -DLLVM_ENABLE_ZSTD=OFF \
	-DLLVM_ENABLE_LIBXML2=OFF -DLLVM_ENABLE_TERMINFO=OFF \
	-DLLVM_ENABLE_LIBEDIT=OFF -DLLVM_ENABLE_LIBPFM=OFF \
	-DLLVM_ENABLE_PLUGINS=OFF -DLLVM_ENABLE_PIC=OFF \
	-DLLVM_ENABLE_BACKTRACES=OFF -DLLVM_ENABLE_CRASH_OVERRIDES=OFF \
	-DLLVM_ENABLE_UNWIND_TABLES=OFF \
	-DLLVM_ENABLE_LIBCXX=ON \
	-DLLVM_BUILD_TOOLS=ON -DLLVM_INCLUDE_TESTS=OFF \
	-DLLVM_INCLUDE_EXAMPLES=OFF -DLLVM_INCLUDE_BENCHMARKS=OFF \
	-DLLVM_INCLUDE_UTILS=OFF -DLLVM_INCLUDE_DOCS=OFF \
	-DCLANG_ENABLE_STATIC_ANALYZER=OFF -DCLANG_ENABLE_ARCMT=OFF \
	-DCLANG_INCLUDE_TESTS=OFF -DCLANG_INCLUDE_DOCS=OFF \
	-DCLANG_BUILD_TOOLS=OFF -DCLANG_ENABLE_CLANGD=OFF \
	-DCLANG_TOOL_CLANG_LINKER_WRAPPER_BUILD=OFF \
	-DLLD_BUILD_TOOLS=ON
# tools/mknative.py takes the build files and the generated code from here
[ "$configure" != only ] || exit 0
ninja -C "$build" ${jobs:+-j $jobs} ${tools:-clang lld llvm-ar llvm-ranlib \
	llvm-nm llvm-objdump llvm-readelf}
