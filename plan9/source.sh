#!/bin/sh
# Make the source bundle, which builds clang on 9front with mk alone
# (README.md, On Plan 9):
#
#	[cxx9=dir] plan9/source.sh outdir
#
# outdir/clang-RELEASE-src.tgz has what the build reads of the commit
# checked out here, and in cxx9 the C library under libc++; cxx9 is as
# for build-kencc-cxx.sh.  The same commits give the same file.
set -e
out=$(cd "$1" && pwd)
cxx9=${cxx9:-$HOME/cxx9}
cd "$(dirname "$0")/.."
release=$(cat plan9/release)
rev=$(cat plan9/cxx/cxx9rev)
dir=clang-$release
tmp=$(mktemp -d)
git archive --prefix="$dir/" HEAD -- LICENSE.TXT plan9 \
	clang/include clang/lib clang/tools/driver cmake \
	compiler-rt/lib/builtins libc/hdr libc/include libc/shared libc/src \
	libcxx/include libcxx/src libcxxabi/include libcxxabi/src \
	libunwind/include lld llvm/include llvm/lib llvm/tools/llvm-ar \
	third-party/siphash \
	':(exclude)lld/docs' ':(exclude)lld/test' ':(exclude)lld/unittests' |
	tar xC "$tmp"
git -C "$cxx9" archive --prefix="$dir/cxx9/" "$rev" | tar xC "$tmp"
tar -C "$tmp" --sort=name --mtime=@"$(git log -1 --format=%ct)" \
	--owner=sys:3 --group=sys:3 --mode=u=rwX,g=rwX,o=rX --format=ustar \
	-c "$dir" | gzip -9n >"$out/$dir-src.tgz"
rm -rf "$tmp"
ls -l "$out/$dir-src.tgz"
