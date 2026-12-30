# clang for Plan 9

This branch teaches clang to make Plan 9 (9front) programs, and holds
what those programs need at run time. The goal is a clang that runs on
9front and builds itself there.

    clang --target=x86_64-unknown-plan9 --sysroot=$root -o 6.out hello.c

On Plan 9 itself the sysroot is /, and the target is the default.

There is a second mode, --target=x86_64-unknown-plan9-kencc or
aarch64-unknown-plan9-kencc, in which clang writes Plan 9 object files
that 6l or 7l links with 6c's or 7c's and with the system's own
libraries.  It is described in interop.md; the rest of this file is
about the first mode, which is for amd64 only.


## How a program is made

1. clang compiles C and C++ to ELF objects, with the processor's usual
   calling convention (System V on amd64).
2. ld.lld links them statically, with a linker script that puts text
   and data where the Plan 9 kernel loads an a.out: text at 0x200028
   (just past the 40-byte header at 0x200000), data on the next 2 MB
   boundary, bss on the next page after data.
3. elf2aout writes the a.out(6): the header, text, data and a Plan 9
   symbol table made from the ELF one, so nm(1) and acid's symbols
   work.

The driver (clang/lib/Driver/ToolChains/Plan9.cpp) runs steps 2 and 3
as one link.

The C library is APE, 9front's POSIX environment, rebuilt by clang from
9front's own sources (/sys/src/ape). Only the part that meets the
kernel is new, because the kernel speaks the Plan 9 compilers'
convention: process entry, system call stubs, note handlers, setjmp.
C++ uses LLVM's libc++ and libc++abi on top of APE.


## Choices, and why

Simplest design that reaches the goal, with its imperfections written
down rather than engineered away.

ELF objects, not Plan 9 objects. Plan 9's .6/.8/.7 objects are not
machine code but half-assembled instructions that the Plan 9 linkers
finish; writing them from LLVM means a new object writer per
architecture and a new calling convention in the code generator. A
self-hosting clang doesn't need to link with 6c-compiled objects,
because the C library is rebuilt by clang anyway. So objects are ELF and
the only thing in Plan 9's own format is the final a.out. The mode that
does mix with 6c converts its ELF objects too, one at a time.

lld and a converter, not an a.out writer in lld. LLVM's lld developers
advised against a.out support in lld (2022) and suggested a separate
converter; elf2aout is about 400 lines of plain C.

The Plan 9 compilers' data model. long is 32 bits, as in 6c, and long
double is double. Every Plan 9 header and the kernel's structures (Tos,
Waitmsg, the a.out header) are written for that, so APE compiles and
runs unchanged. size_t, ptrdiff_t and intptr_t are 64 bits on amd64,
which APE's own headers got wrong (32-bit size_t); clang's stddef.h and
stdint.h replace them. wchar_t is 32 bits, like Rune.

The usual calling convention. Code built by clang only calls code
built by clang, except for the kernel; so this mode doesn't use the Plan 9
calling convention, and the boundary is a few small assembly files.

Emulated TLS. amd64 Plan 9 has no user thread pointer, so
thread_local goes through __emutls_get_address (ape/port/emutls.c).

APE rather than Plan 9's own libc. libc++ and LLVM need POSIX: stdio,
unistd, errno, fork and exec. APE has all of it. What it lacks goes in
ape/port: C99 math, fenv, wide characters, mmap, poll, sigaction with
SA_SIGINFO, realpath and the like. A file of APE that must change is
copied there whole and dropped from the build of APE's own directory,
so the 9front tree is never edited.

C99 math from LLVM's libc. APE has C89's math only. LLVM's libc
(libc/src/math) has the rest, correctly rounded, as C++ sources that
compile on their own; ape/mkfile builds the ones needed into libap.a.

Floating point traps off. Plan 9 starts processes with invalid
operation, divide by zero and overflow trapping; C and C++ code expects
IEEE results. The process entry sets the default environment.

One thread. APE's pthreads are single-threaded stubs, and LLVM is
built with LLVM_ENABLE_THREADS off. libc++ still has threads on, so
mutexes and call_once work.

mmap by copying. Plan 9 has no file mapping. mmap reads the file into
memory and, for a shared writable mapping, writes it back on msync and
munmap. LLVM maps files to read them and to write its outputs; both
work.

Wide characters are Unicode code points and the multibyte form is
UTF-8, as everywhere in Plan 9, with one locale. The wide printf and
scanf convert the format and use the byte functions.


## Layout

    elf2aout/      the ELF to a.out converter
    elf2obj/       the ELF to .6 converter, for mixing with 6c
    kencc/         a header for that mode
    cxx/           its C++ library
    native/        what cmake and Python make elsewhere, for Plan 9
    tools/         the scripts that make native/
    source.sh      makes the source bundle
    mkfile         builds and installs all of it on Plan 9
    lib/           linker scripts, one per architecture
    man/           clang(1)
    release        the package's release
    ape/           APE for clang:
      mkfile         builds libap.a from 9front's /sys/src/ape/lib/ap
      include/       APE's headers (/sys/include/ape), adjusted
      port/          what clang-built code needs beyond APE
      amd64/         process entry, system calls, setjmp, notes

Installed below the sysroot:

    sys/include/clang/ape       APE's headers
    $objtype/include/clang/ape  the machine-dependent ones (ureg.h)
    $objtype/lib/clang          plan9.ld, libap.a, libc++.a, ...


## Building

On Linux, with plan9port's mk on the path and a 9front tree in $root:

    cmake -G Ninja llvm -DLLVM_ENABLE_PROJECTS='clang;lld' ...
    ninja clang lld llvm-ar
    cc -o bin/elf2aout plan9/elf2aout/elf2aout.c
    cd plan9/ape && mk ROOT=$root CC=.../bin/clang AR=.../bin/llvm-ar install

Then libc++ and libc++abi (plan9/build-runtimes.sh) and clang, ld.lld
and llvm-ar for Plan 9 (plan9/build-llvm.sh), cross-compiled into a
build directory of a.out files.

clang's own headers go in /$objtype/lib/clang/<major version> (the
build directory's lib/clang/<version>/include): on Plan 9 clang runs
as /bin/clang, a union, so it is configured with that absolute path.

### The package

plan9/build-host.sh builds the compiler for Linux and plan9/package.sh
all the rest, into one file laid out from /:

    plan9/build-host.sh host
    cxx9=$HOME/cxx9 plan9/package.sh $root host/bin build

GitHub does both for each change of this branch
(.github/workflows/plan9-package.yml), and also builds it on 9front:
the last release's clang builds the source bundle (test/native.rc), and
pack.sh makes the package of what that installs.  test/package.rc tests
both packages on 9front, the system of its branch next.  A note on the
run says whether the two are identical.

Every change to plan9/release, such as 23.1.7-1 to 23.1.7-2, makes a
release, if all of that is well: the package built on 9front and the
source bundle.  It has a file named source too, for
dist/replica/index/clang in 9front: the package's address and SHA-256.

There is one package, for amd64, as clang runs only there.  It has the
libraries for arm64 programs too.

### On Plan 9

The source bundle of a release, clang-RELEASE-src.tgz, builds with mk
alone, on amd64:

    gunzip <clang-*-src.tgz | tar x
    cd clang-*/plan9; NPROC=4 mk all

So does a checkout, with one of cxx9 at the revision in cxx/cxx9rev as
$home/src/cxx9, or where CXX9= says.

It takes a clang to compile C++, as 6c doesn't: the first one comes from
a cross build, as /$objtype/bin/clang, ld.lld and llvm-ar, with the
libraries and headers installed (Layout, above).  After that each clang
builds the next.

mk all runs these, each of which also works alone and installs what the
next one needs (ROOT=/dir installs elsewhere):

    tools    elf2aout and elf2obj
    ape      libap.a and APE's headers
    cxx      libc++ over APE
    kencc    libc++ for programs that mix with 6c's or 7c's objects
    llvm     clang, ld.lld and llvm-ar
    doc      clang(1) and the license

In a virtual machine with 4 processors all of it takes about 80 minutes
with KVM; with NPROC=3 and without KVM, llvm took five and a half hours.
The build adds 1.2 GB to the checkout.  The clang, ld.lld and llvm-ar that were there are kept as
*.old.

Three clangs at once need about 2 GB for programs, and run out with
less ("Insufficient physical memory"): lower NPROC, or have the kernel
keep less for itself, as with *kernelpercent=15 in plan9.ini on a
machine of 2.7 GB.  mk goes on where it stopped.

plan9/source.sh makes the bundle, on Linux, and has the list of
directories that this reads.

Plan 9 has no cmake, ninja or Python, so native/$objtype holds their
output: the mkfiles, made from cmake's build.ninja, and the files that
cmake, tablegen and Python write.  After a merge from upstream, or a
change to a .td or CMakeLists.txt file, make them again on Linux and
commit them with it:

    plan9/tools/mknative.py $root build/bin tmpdir

build/bin has this tree's clang and tablegens.


## Self-hosting

clang built on 9front by the cross-built clang (stage 2), and clang
built on 9front by that one (stage 3), are byte-identical, and both
are byte-identical to the cross-built clang: the build is
deterministic and independent of the host.  The same holds for ld.lld
and llvm-ar.


## Known imperfections

- No pc/line table and no frame information in the a.out: acid and db
  see symbols but cannot show source lines or walk the stack.
- APE's headers are copied into this tree; 9front changes to them reach
  clang-built programs only when copied again.
- thread_local variables are shared by processes that share memory.
- APE prints no Plan 9 format verbs, and #pragma varargck and #pragma
  lib are ignored: libraries are named on the link line.
- %lc and %ls are not understood by the wide printf and scanf.
- Wide character classes are exact for Latin-1 only; above it, case is
  known for Latin, Greek, Cyrillic and Armenian, and other letters are
  letters without case.
- A note gives a SA_SIGINFO handler only si_signo.


## Status

See the project board "Plan 9 support in clang". In short: on amd64
clang, ld.lld and llvm-ar build themselves on 9front.  For arm64 there
are objects for 7l, C and C++; clang itself doesn't run there yet.
