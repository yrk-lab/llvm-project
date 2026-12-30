#!/bin/sh
# Cross build all that clang for Plan 9 is, and make the package:
#
#	[cxx9=dir] plan9/package.sh root bindir builddir
#
# root: a 9front tree to build with, which gets everything installed;
# bindir: the host build's bin (build-host.sh); builddir: where to
# build.  mk, with rc, has to be on the path (plan9port's, or 9base's).
# cxx9 is as for build-kencc-cxx.sh.
#
# clang runs on amd64 only.  The package has the libraries for
# programs on amd64 and arm64, laid out from /, and is
# builddir/clang-RELEASE-9front-amd64.tgz, with the release in
# plan9/release.  The same sources give the same file.
set -e
root=$(cd "$1" && pwd)
bin=$(cd "$2" && pwd)
mkdir -p "$3"
build=$(cd "$3" && pwd)
src=$(cd "$(dirname "$0")/.." && pwd)
release=$(cat "$src/plan9/release")
major=${release%%.*}

(cd "$src/plan9/ape" &&
	mk ROOT="$root" CC="$bin/clang" AR="$bin/llvm-ar" install)
lib=$root/amd64/lib/clang
mkdir -p "$lib/$major" "$root/sys/include/clang/kencc"
cp -r "$bin/../lib/clang/$major/include" "$lib/$major/"
cp "$src/plan9/kencc/include/u.h" "$root/sys/include/clang/kencc/"

"$src/plan9/build-runtimes.sh" "$root" "$bin" "$build/cxx"
for i in amd64 arm64; do
	objtype=$i "$src/plan9/build-kencc-cxx.sh" "$root" "$bin" "$build/kencc-$i"
done
tools='clang lld llvm-ar' "$src/plan9/build-llvm.sh" "$root" "$bin" "$build/llvm"

cp "$build/llvm/bin/clang" "$build/llvm/bin/llvm-ar" "$root/amd64/bin/"
cp "$build/llvm/bin/lld" "$root/amd64/bin/ld.lld"
for i in elf2aout elf2obj; do
	"$bin/clang" --target=x86_64-unknown-plan9 --sysroot="$root" \
		-D_POSIX_SOURCE -D_PLAN9_SOURCE -D_BSD_EXTENSION \
		-D_SUSV2_SOURCE -D_C99_SNPRINTF_EXTENSION \
		-D_LIMITS_EXTENSION -D_RESEARCH_SOURCE \
		-O2 -w -o "$root/amd64/bin/$i" "$src/plan9/$i/$i.c"
done
mkdir -p "$root/sys/man/1"
cp "$src/plan9/man/clang" "$root/sys/man/1/"
{
	cat "$src/LICENSE.TXT"
	echo
	echo 'libap.a and the headers in ape are from 9front, whose license is:'
	echo
	cat "$root/lib/legal/mit"
} >"$lib/LICENSE"

date=$(git -C "$src" log -1 --format=%ct) "$src/plan9/pack.sh" "$root" "$build"
