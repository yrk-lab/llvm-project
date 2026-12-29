clang, ld.lld and llvm-ar for 9front on amd64, with the C and C++
libraries for making amd64 and arm64 programs.

With 9front's catalogue, dist(1): `dist/pull clang`. Without it, unpack
the file over /:

    cd / && gunzip < clang-*-9front-amd64.tgz | tar x

clang(1) in it says how to use it. The file `source` has the package's
address and SHA-256 for the catalogue.
