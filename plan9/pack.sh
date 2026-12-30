#!/bin/sh
# Pack what is clang's in a 9front tree, on Linux: package.sh's last step,
# and how a build on 9front becomes a package:
#
#	date=seconds plan9/pack.sh root outdir
#
# root: the tree; the package is outdir/clang-RELEASE-9front-amd64.tgz,
# its files dated date.  The same files give the same package.
set -e
f=$2/clang-$(cat "$(dirname "$0")/release")-9front-amd64.tgz
tar -C "$1" --sort=name --mtime=@"$date" \
	--owner=sys:3 --group=sys:3 --mode=u=rwX,g=rwX,o=rX --format=ustar -c \
	amd64/bin/clang amd64/bin/ld.lld amd64/bin/llvm-ar \
	amd64/bin/elf2aout amd64/bin/elf2obj \
	rc/bin/clang++ rc/bin/c++l \
	sys/man/1/clang sys/include/clang \
	amd64/include/clang amd64/lib/clang \
	arm64/include/clang arm64/lib/clang |
	gzip -9n >"$f"
ls -l "$f"
