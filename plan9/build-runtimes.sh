#!/bin/sh
# Cross build libc++ and libc++abi for Plan 9 with this tree's clang,
# and install them into the sysroot (APE must be installed there):
#
#	plan9/build-runtimes.sh root bindir builddir [objtype]
#
# root: the 9front tree (sysroot); bindir: clang, ld.lld, llvm-ar,
# elf2aout; builddir: where to build.  CMake's checks compile
# without linking: libc++ is not there yet to link against.
#
# Threads are on, over APE's single-threaded pthreads: libc++'s
# mutexes and once work, no thread can be started.  No exceptions
# (LLVM does not use them).  Wide characters
# are UTF-8 and Unicode code points, in APE's port/wchar.c;
# random_device reads /dev/random through getentropy.
set -e
root=$1
bin=$2
build=$3
objtype=${4:-amd64}
src=$(cd "$(dirname "$0")/.." && pwd)

cmake -G Ninja -S "$src/runtimes" -B "$build" \
	-DCMAKE_TOOLCHAIN_FILE="$src/plan9/cmake/plan9-$objtype.cmake" \
	-DPLAN9_ROOT="$root" -DPLAN9_BIN="$bin" \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY \
	-DLLVM_ENABLE_RUNTIMES="libcxx;libcxxabi" \
	-DLIBCXX_ENABLE_SHARED=OFF -DLIBCXXABI_ENABLE_SHARED=OFF \
	-DLIBCXX_ENABLE_STATIC=ON -DLIBCXXABI_ENABLE_STATIC=ON \
	-DLIBCXX_ENABLE_EXCEPTIONS=OFF -DLIBCXXABI_ENABLE_EXCEPTIONS=OFF \
	-DLIBCXX_ENABLE_WIDE_CHARACTERS=ON \
	-DLIBCXX_ENABLE_FILESYSTEM=ON \
	-DLIBCXX_ENABLE_RANDOM_DEVICE=ON \
	-DLIBCXX_ENABLE_TIME_ZONE_DATABASE=OFF \
	-DLIBCXX_ENABLE_THREADS=ON -DLIBCXX_HAS_PTHREAD_API=ON \
	-DLIBCXXABI_ENABLE_THREADS=ON -DLIBCXXABI_HAS_PTHREAD_API=ON \
	-DLIBCXX_HAS_PTHREAD_LIB=OFF -DLIBCXX_HAS_RT_LIB=OFF \
	-DLIBCXXABI_HAS_PTHREAD_LIB=OFF \
	-DLIBCXX_CXX_ABI=libcxxabi \
	-DLIBCXXABI_USE_LLVM_UNWINDER=OFF \
	-DLIBCXX_INCLUDE_TESTS=OFF -DLIBCXXABI_INCLUDE_TESTS=OFF \
	-DLIBCXX_INCLUDE_BENCHMARKS=OFF \
	-DLIBCXX_INSTALL_INCLUDE_DIR="$root/sys/include/clang/c++/v1" \
	-DLIBCXX_INSTALL_INCLUDE_TARGET_DIR="$root/$objtype/include/clang/c++/v1" \
	-DLIBCXX_INSTALL_LIBRARY_DIR="$root/$objtype/lib/clang" \
	-DLIBCXXABI_INSTALL_LIBRARY_DIR="$root/$objtype/lib/clang" \
	-DCMAKE_INSTALL_PREFIX="$root/$objtype/lib/clang"
# tools/mknative.py takes the build files and the generated code from here
[ "$configure" != only ] || exit 0
ninja -C "$build" ${jobs:+-j $jobs} cxx cxxabi
ninja -C "$build" install-cxx install-cxxabi
