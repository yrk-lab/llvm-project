#!/bin/sh
# Cross build libc++ for C++ that mixes with the system's own compilers
# (--target=...-unknown-plan9-kencc), with this tree's clang, and
# install it into the sysroot; interop.md describes it:
#
#	[objtype=arm64] [cxx9=dir] plan9/build-kencc-cxx.sh root bindir builddir
#
# root: the 9front tree (sysroot); bindir: clang, elf2obj and llvm-ar;
# builddir: where to build.  cxx9 is a checkout of the C library under
# libc++, ~/cxx9 if not said, at the revision in cxx/cxx9rev.  libc++,
# libc++abi and it become one library.
set -e
root=$1
bin=$2
build=$3
objtype=${objtype:-amd64}
cxx9=${cxx9:-$HOME/cxx9}
case $objtype in
amd64)	target=x86_64-unknown-plan9-kencc O=6;;
arm64)	target=aarch64-unknown-plan9-kencc O=7;;
*)	echo "no clang for $objtype" >&2; exit 1;;
esac
src=$(cd "$(dirname "$0")/.." && pwd)
inc=$root/sys/include/clang/kencc-c++
lib=$root/$objtype/lib/clang/kencc

mkdir -p "$inc" "$lib" "$build/rt" "$build/clang"
rm -rf "$inc/c"
cp -r "$cxx9/include" "$inc/c"
cp -r "$cxx9/clang/include/." "$inc/c"

cmake -G Ninja -S "$src/runtimes" -B "$build" \
	-DCMAKE_TOOLCHAIN_FILE="$src/plan9/cmake/plan9-kencc-$objtype.cmake" \
	-DPLAN9_ROOT="$root" -DPLAN9_BIN="$bin" \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY \
	-DLLVM_ENABLE_RUNTIMES="libcxx;libcxxabi" \
	-DLIBCXX_ENABLE_SHARED=OFF -DLIBCXXABI_ENABLE_SHARED=OFF \
	-DLIBCXX_ENABLE_STATIC=ON -DLIBCXXABI_ENABLE_STATIC=ON \
	-DLIBCXX_ENABLE_EXCEPTIONS=ON -DLIBCXXABI_ENABLE_EXCEPTIONS=ON \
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
	-DLIBCXX_INSTALL_INCLUDE_DIR="$inc/v1" \
	-DLIBCXX_INSTALL_INCLUDE_TARGET_DIR="$root/$objtype/include/clang/kencc-c++/v1" \
	-DCMAKE_INSTALL_PREFIX="$build/install"
# tools/mknative.py takes the build files and the generated code from here
[ "$configure" != only ] || exit 0
# ninja doesn't know that a new compiler makes new objects
if [ -f "$lib/libc++.a" ] && [ "$bin/clang" -nt "$lib/libc++.a" ]; then
	ninja -C "$build" -t clean
fi
ninja -C "$build" -k 0 ${jobs:+-j $jobs} cxx cxxabi
ninja -C "$build" install-cxx-headers install-cxxabi-headers

cc="$bin/clang --target=$target --sysroot=$root -O2"
# cxx9's files.mk: CXXRT and CXXCLANG, the names of the sources
list() {
	sed -n ':a; /\\$/{N; s/\\\n//; ba}; s/^'"$1"'=//p' "$cxx9/files.mk"
}
for f in $(list CXXRT) tm9front; do
	$cc -Wno-c23-extensions -c "$cxx9/rt/$f.c" -o "$build/rt/$f.$O"
done
for f in $(list CXXCLANG) $(list "CXXCLANG$objtype") callmain; do
	$cc -Wno-c23-extensions -I "$cxx9/rt" -I "$root/sys/src/libthread" \
		-c "$cxx9/clang/$f.c" -o "$build/clang/$f.$O"
done
$cc -isystem "$inc/c" -c "$src/compiler-rt/lib/builtins/emutls.c" -o "$build/rt/emutls.$O"
# 16-byte atomics (std::atomic of two words) under a lock
$cc -isystem "$inc/c" -c "$src/compiler-rt/lib/builtins/atomic.c" -o "$build/rt/atomic.$O"
for f in udivti3 umodti3 udivmodti4 divti3 modti3 floattidf floattisf clzti2 ctzti2 \
	floatuntidf floatuntisf fixdfti fixunsdfti fixsfti fixunssfti; do
	$cc -c "$src/compiler-rt/lib/builtins/$f.c" -o "$build/rt/$f.$O"
done

# the function-local statics' guards and thread_local's destructors are
# cxx9's rt/thread.c's, and the threads' caught exceptions unwind.c's
mv "$build/clang/callmain.$O" "$lib/"
mkdir -p "$root/rc/bin"
cp "$cxx9/clang/c++l" "$root/rc/bin/"
cp "$cxx9/clang/clang++" "$root/rc/bin/"
rm -f "$lib/libc++.a"
"$bin/llvm-ar" rcs "$lib/libc++.a" "$build"/rt/*.$O "$build"/clang/*.$O $(find "$build/libcxx" "$build/libcxxabi" \
	-name '*.o' ! -name 'cxa_guard.*' ! -name 'cxa_thread_atexit.*' \
	! -name 'cxa_exception_storage.*' ! -path '*experimental*' | sort)
