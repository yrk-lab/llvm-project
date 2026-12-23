# Mixing clang with 6c and 6l

On amd64 clang can stand in for 6c: it writes .6 files that 6l links with
6c's own and with the system's libraries.

    clang --target=x86_64-unknown-plan9-kencc -O2 -c -o x.6 x.c
    6l -o x x.6 y.6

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
#pragma pack.  #pragma lib works.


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


## Where it is in LLVM

The triple x86_64-unknown-plan9-kencc (isPlan9KenCC, isTargetKenCC64)
selects:

- the data layout: vectors and the stack aligned to 8;
- the calling convention, for calls in the source and for the ones the
  backend makes itself, such as memmove;
- an empty list of preserved registers, with R14 and R15 reserved;
- the absolute address form in the x86 encoder;
- in clang, how structs are laid out, passed and returned;
- in the driver, the language options, the system's headers, elf2obj,
  and 6l for linking.

The archive format is in llvm/lib/Object: Plan9Object.cpp takes the
symbol names out of a .6 file.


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


## Tests

test/kencc holds programs to build with 6c and clang and mix:

- caller.c and callee.c: every kind of argument and result, both ways;
- layout.c: sizes, offsets, bit-fields and enum types, to compare with
  6c's output;
- embed.c: unnamed members;
- dyn.c: alloca and variable length arrays;
- crash.c: a crash below libc's qsort, for acid's stack trace.

Beyond these, clang compiles all 155 single-file commands in
/sys/src/cmd, and they link with a libc and libbio whose C members are
clang's too.  36 of them were compared with the system's own; all
print the same but ar, which ends a 16-character name with whatever
follows it on the stack.  clang running on 9front builds grep, diff,
gzip, bzip2, mk and rc through their own mkfiles.

Larger programs were built the same way and run next to 6c's builds:
minigl (an OpenGL subset), GLQuake and Warzone 2100, with up to 200 files,
linked with libraries built by 6c.  Their pictures are the same, but for
a few pixels in GLQuake that come from a float times PI/180.


## Not planned

- ld.lld reading .6 files.  ld.lld would need 6l's instruction selection
  and encoding.  6l does the linking when the two are mixed.
- C++ in this mode.  It needs libc++ built against the system libc and
  weak symbols, which .6 files only have as DUPOK.
- Other architectures.  Their linkers need the same study first.
