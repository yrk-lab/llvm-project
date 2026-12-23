# clang for Plan 9

This branch teaches clang to make Plan 9 (9front) programs, and holds
what those programs need at run time. The goal is a clang that runs on
9front and builds itself there.

    clang --target=x86_64-unknown-plan9 --sysroot=$root -o 6.out hello.c

On Plan 9 itself the sysroot is /, and the target is the default.

On amd64 there is a second mode, --target=x86_64-unknown-plan9-kencc,
in which clang writes Plan 9 object files that 6l links with 6c's and
with the system's own libraries.  It is described in interop.md; the
rest of this file is about the first mode.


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
    lib/           linker scripts, one per architecture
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

Building on Plan 9: there is no cmake or ninja there, so the cross
build's build.ninja is turned into a mkfile:

    plan9/tools/ninja2mk.py -r linuxpath=plan9path ... \
        -x CUSTOM_COMMAND build.ninja bin/clang bin/lld bin/llvm-ar >mkfile

-x leaves out tablegen and the copying of headers: their output is
taken from the cross build directory, copied over without the
objects.  The source tree needs llvm, clang, lld, cmake, third-party,
libc (LLVM's math, shared/) and libunwind (a Mach-O header lld
includes).  Then, with the cross-built tools as /$objtype/bin/clang,
ld.lld and llvm-ar:

    cd builddir; NPROC=4 mk all

With 4 processors this takes about 3 hours.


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

See the project board "Plan 9 support in clang". In short: amd64 only
so far; clang, ld.lld and llvm-ar build themselves on 9front.
