# Mixing clang with 6c and 6l, or 7c and 7l

On amd64 and arm64 clang can stand in for the system's compiler: it writes
.6 or .7 files that 6l or 7l links with 6c's or 7c's own and with the
system's libraries.

    clang --target=x86_64-unknown-plan9-kencc -O2 -c -o x.6 x.c
    6l -o x x.6 y.6

    clang --target=aarch64-unknown-plan9-kencc -O2 -c -o x.7 x.c
    7l -o x x.7 y.7

What follows is written for amd64.  All of it holds for arm64 with 7c and
7l in place of 6c and 6l, but for what "arm64" below says.

llvm-ar reads and writes Plan 9 archives of such files, and 6l, ar and
nm read what it writes.

In a mkfile only CC changes, here on 9front itself:

    mk 'CC=clang --target=x86_64-unknown-plan9-kencc -c -O2' all

6c's options in CFLAGS (-FTVw, -p) are accepted and do nothing.

The ELF route (ld.lld, then elf2aout, with APE built by clang) stays as
it is, for C++ and for clang itself.  This is a second mode beside it.


## What it accepts

The system's headers and libc, and Plan 9 C: the driver passes
-fplan9-extensions, which adds

- unnamed struct members that convert: a struct, or a pointer to one, is
  accepted where its unnamed member's type is wanted, and x.Type names
  the member;
- a member that hides one of the same name in an unnamed member;
- enum constants that each keep the type of their value, so that
  Day = (vlong)24*3600 is a vlong; the enum has the largest of them;
- .field value in an initializer, without the equals sign;
- hex escapes that end when the character is full: "\x7fELF".

Structs are laid out as 6c does it, including bit-fields and
#pragma pack, when their header has a #pragma lib or #pragma src line of
its own, as the system's have.  Those of any other file, C's too, have
the usual layout: 6c rounds every struct's size up to 8 bytes and puts a
struct member on 8.  So each header of a library that 6c compiles needs
the line, not only the one that includes the others.


## What differs from 6c

- Arithmetic on narrow unsigned types.  6c keeps them unsigned: a uchar
  plus a short is a uint.  clang follows the C standard and makes it an
  int.  A comparison or a right shift of a negative result differs.
- A float times a double constant.  6c rounds the constant to float and
  multiplies in single precision; it does the same for float op= double.
  clang follows the C standard and calculates in double, so the last bit
  of a result can differ.
- Floating point enum constants are not accepted.
- acid shows source lines and walks the stack, but it doesn't know the
  names of clang's parameters and local variables.
- Data is aligned to 8 at most.  A variable declared with a larger
  alignment is an error.


## What 6c does at a call

- The first argument goes in BP if it is an integer or a pointer.  It
  also has a slot at 0(SP) in the caller's frame, which the caller
  leaves unset and the callee may store into.
- Every other argument is on the stack, in 8-byte slots, including
  floating point ones and a floating point first argument.
- A narrow argument fills only the low bytes of its slot.  The rest is
  garbage.
- A struct argument is copied into the argument area, rounded up to
  8 bytes, even when it is first.
- Integers and pointers return in AX, floating point in X0.
- A struct returns through a hidden pointer, passed as if it were the
  first argument: in BP, with the slot at 0(SP) kept.
- The callee preserves only SP.  R14 and R15 are left alone, because
  the kernel keeps extern register variables there.
- SP is aligned to 8 bytes only, not 16.
- Variadic functions use the same layout, so va_list is a plain pointer
  into the argument area.


## A .6 file without translating instructions

A .6 file is a list of 6l's own pseudo-instructions.  Translating every
x86 instruction into them would be a large job with gaps, since 6l does
not know all the instructions clang uses.

It is not needed.  6l accepts BYTE, WORD, LONG and QUAD in a function
and copies their values out unchanged, and LONG and QUAD also accept the
address of a symbol.  So elf2obj starts from the finished machine code
in clang's ELF object:

- Code becomes BYTE to QUAD.
- A call to a symbol becomes a real CALL, which is always 5 bytes in 6l,
  the same as in the ELF object, so offsets inside a function hold.
- The instruction that makes the frame is left to 6l, which gets the
  frame's size with the TEXT.  That is how acid finds the caller.
- A 32-bit absolute address becomes LONG $sym+off(SB).
- Data becomes DATA and GLOBL, 8 bytes at a time.  Pointers in data and
  jump tables become DATA with the symbol's address.
- Line numbers go on each pseudo-instruction, with HISTORY records for
  the file names.

The driver runs it after the compiler, as it runs elf2aout after ld.lld.
Anything it cannot express is an error, never a guess.


## What clang avoids in this mode

- PC-relative data addresses: 6l has no pseudo-instruction for them.
  The x86 encoder writes the absolute form instead, which is what 6l
  itself does.  Programs link below 2G and the kernel in the top 2G, so
  32 signed bits are enough.
- Jumps to another function: 6l picks a 2 or 5 byte form, which would
  move the code after it.  Tail calls are turned off.
- 16-byte alignment: 6l aligns data to 8 at most, and SP is only
  8-aligned.  The data layout gives vectors an alignment of 8, so clang
  uses unaligned loads.
- BP as the frame pointer: it carries the first argument at every call.
  Functions that need a frame pointer (alloca, variable length arrays)
  use BX, and the backend's separate base pointer moves from BX to R12.


## arm64

What 7c does at a call:

- The first argument goes in R0 if it is an integer or a pointer, and has
  a slot at 8(SP) too, which the callee may store into.  0(SP) is for the
  link register of the function that is called.
- The other arguments follow in 8-byte slots, floating point ones too.
  Structs are copied there, rounded up to 8 bytes.
- Results are in R0 and F0, and a struct's goes through a hidden pointer
  that is passed as the first argument.
- The callee preserves only SP.  R26 to R28 are left alone.

A .7 file made by clang holds WORDs, but for what 7l has to see:

- A call is a BL and a symbol's address a MOV $sym+off(SB), which 7l makes
  with one instruction, as in the ELF object, so offsets inside a function
  hold.
- The instructions that make the frame and leave it are 7l's.
- Data becomes DATA and GLOBL, as on amd64.

What clang avoids:

- ADRP and the global offset table: every address is one ADR.
- Variables merged into one, as 7l knows each by one name.
- X29 as a frame pointer, unless the size of the frame isn't known when
  compiling, or a variable is aligned to more than SP is.  It is the
  function's own then, so callers save it around calls.


## Code called from assembly or a JIT

Such code usually follows the processor's own convention: System V's on
amd64, AAPCS on arm64.  A function for it to call, or a pointer to it, is
declared `__attribute__((sysv_abi))` on amd64 and
`__attribute__((pcs("aapcs")))` on arm64.  The function takes its
arguments in that convention's registers and keeps the registers that
the convention preserves, which 6c's and 7c's functions don't.

On arm64 one of those is R28, from which 7c's code finds its data.  The
caller may have anything there, so the function saves it and sets it to
setSB before it does anything else.  va_start isn't supported in one.
Two more things follow for a program with a JIT:

- A note may come while R28 holds something else, and libc's note
  handlers are 7c's code.  cxx9 (clang/notearm64.c) has a notify that
  sets R28 first.
- User code may not clean the caches, and memory is not executable
  until segflush has been called on it.  Call it after writing code.

Assembly in a C file may have global names inside one section, as an
interpreter has: elf2obj makes a TEXT of each, and nothing is put between
them.  On arm64 it may take an address with ADR, and jump to another
function with B, which goes by way of R16.


## Where it is in LLVM

The triples x86_64-unknown-plan9-kencc and aarch64-unknown-plan9-kencc
(isPlan9KenCC, isTargetKenCC64 and isTargetKenCC) select:

- the data layout: vectors and the stack aligned to 8;
- the calling convention, for calls in the source and for the ones the
  backend makes itself, such as memmove;
- an empty list of preserved registers, with R14 and R15 reserved;
- the absolute address form in the x86 encoder, and on arm64 ADR;
- in clang, how structs are laid out, passed and returned;
- in the driver, the language options, the system's headers, elf2obj,
  and 6l or 7l for linking.

The archive format is in llvm/lib/Object: Plan9Object.cpp takes the
symbol names out of a .6 or .7 file.


## Archives

6l wants an archive to begin with a member named __.SYMDEF.  For each
symbol it holds a type letter, the member's offset as 4 little-endian
bytes, and the name ending in a zero byte.  llvm-ar writes this when the
first member is a .6 file, or with --format=plan9.  Member names are cut
to 16 characters, as ar does.

llvm-ar sets the members' dates to 0 unless told otherwise.  mk looks at
these dates for lib.a(member) targets, so use the U modifier there:
llvm-ar rcU.


## Installing

    cc -o bin/elf2obj plan9/elf2obj/elf2obj.c
    mkdir -p $root/sys/include/clang/kencc
    cp plan9/kencc/include/u.h $root/sys/include/clang/kencc

elf2obj goes beside clang.  To link through clang, 6l has to be in the
sysroot's bin or on the path.


## C++

clang++ makes .6 files as well, and they link with 6c's objects and the
system's libraries:

    clang++ --target=x86_64-unknown-plan9-kencc -c a.cc
    6c b.c
    c++l -o prog a.6 b.6

libc++ is version 23, built over the system's own libc rather than APE,
so a program can use libdraw, libbio and libthread beside it.

The C library under libc++, with its headers and the scripts below, is
cxx9 (github.com/yrk-lab/cxx9), which edg9, a port of another C++ front
end, uses too; plan9/cxx/cxx9rev is the revision that goes with this
tree.  What is where in it:

- c++l, an rc script, links.  6l doesn't know constructors, so elf2obj
  gives each object's table of them a global name with its priority in it.
  c++l links once, sees with nm which tables came along, and links again
  with a list of them.  clang++ calls it when it links.
- clang++, also an rc script, is clang's C++ driver on 9front.
- clang/callmain.c replaces libc's _callmain, which _main calls.  It runs
  the constructors, then main, whose value becomes the exit status.  It
  also turns off the floating point traps, as C++ programs expect.
- rt has the rest of the C library that ISO C and POSIX have and libc
  lacks: stdio, threads, time, wide characters, locale.
- clang/unwind.c throws exceptions; libc++abi decides who catches them.
- include and clang/include have the C headers for these.  The system's
  headers are searched after them.

How C++ code sees the system:

- Its headers are extern "C" without saying so.  Include u.h first, as in
  C.  Other libraries' headers need extern "C" around them, unless they
  have it.
- With libc.h, functions that ISO C has too are declared as ISO C does,
  with const and size_t.  time is also ISO's; gmtime, localtime and stat
  are both, told apart by their arguments.
- nil is __null, because C++ doesn't turn a void* into another pointer.
- A string literal is const, so passing one to a char* argument gives a
  warning, which -Wno-writable-strings turns off.
- In extern "C" blocks and the system's headers, a struct may have unnamed
  members, as libbio's Biobuf does, and a pointer to it passes for one to
  such a member.  They have to be written with a typedef's name.
- 6c's layout is for structs that are extern "C" and in a header with
  #pragma lib or #pragma src, as above.  Others have the one C++ code
  expects: libc++ relies on sizes that 6c would round up.

An alignment of more than 8 bytes is cut to 8, with a warning, as 6l gives
no more.  Inline functions and templates are DUPOK symbols, of which 6l
keeps one.  The system's ar rejects them when two members have the same
one; llvm-ar doesn't.

A program that uses threads runs main on a 16 MB stack in shared memory,
because a Plan 9 process's own stack is private to it.  Each std::thread
is a process with a 4 MB stack, or the size pthread_attr_setstacksize
gave.  In a program that uses libthread, with
threadmain, main stays where it is and each std::thread is a process that
proccreate starts.  errno and thread_local variables are each std::thread's
own; threadmain and libthread's other threads and processes share theirs.

Exceptions are LLVM's setjmp ones (-fsjlj-exceptions), as a .6 has no
place for tables of where each function saves what.  A function that
catches or has something to destroy links a record of itself into a list
when it starts, and unlinks it at the end; a throw goes through the list and
jumps.  So:

- An exception passes through 6c's functions, such as qsort, and C's.
- A try costs a little even when nothing is thrown, and so does an object
  with a destructor.  -fno-exceptions avoids it; exceptions pass through
  functions compiled that way without destroying their objects.
- libc's longjmp must not leave such a function, as the list would then
  have its record still.
- Each thread has a list, libthread's too, so threads may switch inside
  try and catch.
- An exception that nothing catches ends in abort, which here stops all of
  the program's processes, not only the one that threw it.

A class with a copy constructor or a destructor is passed by address, and
other structs are copied, as 6c does.

plan9/build-kencc-cxx.sh cross builds and installs all of it:

    cxx9=$HOME/cxx9 plan9/build-kencc-cxx.sh $root build/bin build-kencc-cxx

On Plan 9 itself mk kencc in this directory does (see README.md).


## Tests

test/kencc holds programs to build with 6c and clang and mix:

- caller.c and callee.c: every kind of argument and result, both ways;
- layout.c: sizes, offsets, bit-fields and enum types, to compare with
  6c's output;
- embed.c: unnamed members;
- dyn.c: alloca and variable length arrays;
- frame.c and framec.c: frames that are large, aligned or of a size known
  only when running, setjmp, and calls that change every register;
- crash.c: a crash below libc's qsort, for acid's stack trace;
- mix.cc and mixc.c: C++ with libc++, 6c's objects, libbio and, given an
  argument, libdraw;
- threads.cc: std::thread and what goes with it;
- compat.cc and compat2.cc: a check for each thing C++ code and Plan 9 see
  differently, such as sizes over 4 GB and functions both libraries have;
- libthread.cc: C++ in a libthread program, with std::thread, and how such
  a program exits and aborts;
- many.cc: more static objects than atexit has room for;
- plain.c: a C program linked with c++l;
- except.cc and exceptc.c: exceptions, through 6c's functions and from
  many threads;
- uncaught.cc: must end in std::terminate;
- noexc.cc: must not compile with -fno-exceptions;
- init.cc and init2.cc: constructors and destructors, and their order.

cxx.rc builds, links and runs the C++ ones on 9front and says which fail.
What the compiler itself does is tested in LLVM's own suites, in the files
named plan9-*.

Beyond these, clang compiles all 155 single-file commands in
/sys/src/cmd, and they link with a libc and libbio whose C members are
clang's too, on arm64 as well.  36 of them were compared with the
system's own; all print the same but ar, which ends a 16-character name
with whatever follows it on the stack.  clang running on 9front builds
grep, diff, gzip, bzip2, mk and rc through their own mkfiles.

Larger programs were built the same way and run next to 6c's builds:
minigl (an OpenGL subset), GLQuake and Warzone 2100, with up to 200 files,
linked with libraries built by 6c.  Their pictures are the same, but for
a few pixels in GLQuake that come from a float times PI/180.

Colobot is the large C++ one: 283 files with exceptions, threads, iostreams
and SDL, on libraries built by 6c.  It needed no change for clang but two
missing #includes.  The 175 tests of its script language pass, the game
looks as it does when built with edg9, and it builds on 9front too.


## Not planned

- ld.lld reading .6 files.  ld.lld would need 6l's instruction selection
  and encoding.  6l does the linking when the two are mixed.
- Architectures other than amd64 and arm64.  Their linkers need the same
  study first.
