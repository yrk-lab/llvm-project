clang, ld.lld and llvm-ar for 9front on amd64, with the C and C++
libraries for making amd64 and arm64 programs, built on 9front.

With 9front's catalogue, dist(1): `dist/pull clang`. Without it, unpack
the file over /:

    cd / && gunzip < clang-*-9front-amd64.tgz | tar x

clang(1) in it says how to use it. The file `source` has the package's
address and SHA-256 for the catalogue.

`clang-*-src.tgz` has the sources, which build on 9front with mk alone:

    gunzip <clang-*-src.tgz | tar x
    cd clang-*/plan9 && NPROC=4 mk all

That takes an installed clang, about 2 GB of memory for programs, and
one to six hours. plan9/README.md in it says more.

`clang-*-linux-amd64.tar.xz` is the same clang for Linux (Ubuntu 24.04),
with ld.lld, llvm-ar, elf2aout and elf2obj, to build for 9front there.
