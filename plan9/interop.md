# Mixing clang with 6c and 6l

The plan for making clang's output and the system compiler's
interchangeable on amd64: a mkfile can set CC=clang for some files, link
with 6l, and use the system's own libraries.  Nothing here is built yet.
The facts come from reading 9front's 6c, 6l and ar sources.

The ELF route (ld.lld, then elf2aout, with APE built by clang) stays as
it is, for C++ and for clang itself.  This is a second mode beside it.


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
address of a symbol.  So the writer can start from the finished machine
code in clang's ELF object:

- Code becomes BYTE to QUAD.
- A call to a symbol becomes a real CALL, which is always 5 bytes in 6l,
  the same as in the ELF object, so offsets inside a function hold.
- A 32-bit absolute address becomes LONG $sym+off(SB).
- Data becomes DATA and GLOBL, 8 bytes at a time.  Pointers in data and
  jump tables become DATA with the symbol's address.
- Line numbers go on each pseudo-instruction, with HISTORY records for
  the file names, so acid can show source lines.

This is a converter from ELF to .6, the counterpart of elf2aout, and the
driver runs it after the compiler.


## What clang must avoid in this mode

- PC-relative data addresses: 6l has no pseudo-instruction for them.
  The x86 encoder writes the absolute form instead, which is what 6l
  itself does.  Programs link below 2G and the kernel in the top 2G, so
  32 signed bits are enough.
- Jumps to another function: 6l picks a 2 or 5 byte form, which would
  move the code after it.  Tail calls are turned off.
- 16-byte alignment: 6l aligns data to 8 at most, and SP is only
  8-aligned.  The data layout gives vectors an alignment of 8, so clang
  uses unaligned loads.  A variable declared with a larger alignment is
  an error in the converter.

- BP as the frame pointer: it carries the first argument at every call.
  Functions that need a frame pointer (alloca, variable length arrays)
  use BX, and the backend's separate base pointer moves from BX to R12.

Anything the converter cannot express is an error, never a guess.


## Where it goes in LLVM

The mode is its own triple, x86_64-unknown-plan9-6c, so the ELF route is
untouched.  The triple selects:

- the data layout: vectors and the stack aligned to 8;
- the calling convention, for calls in the source and for the ones the
  backend makes itself, such as memmove: the first value goes in BP if
  it is an integer and not a struct copy, everything else on the stack;
- an empty list of preserved registers, with R14 and R15 reserved;
- the absolute address form in the x86 encoder;
- in clang, how structs are passed and returned, and a va_list that is
  a pointer;
- in the driver, the system's headers and the converter.


## Archives

6l wants an archive to begin with a member named __.SYMDEF.  For each
symbol it holds a type letter, the member's offset as 4 little-endian
bytes, and the name ending in a zero byte.  llvm-ar gains a Plan 9
archive kind that writes this, taking symbol names from the .6 files.


## Steps

1. The calling convention and data layout.  Test: functions called both
   ways between 6c and clang code, covering narrow integers, floats,
   structs by value, struct returns and variadic functions.
2. The converter and the driver option.  Test: a clang object linked by
   6l with the system libc, then one source file of a system command
   replaced at a time.
3. Archives.  Test: a library built by clang and llvm-ar, linked into a
   program built by 6c, and the reverse.
4. Line numbers.  Test: acid shows source lines in clang code.


## Not planned

- ld.lld reading .6 files.  ld.lld would need 6l's instruction selection
  and encoding.  6l does the linking when the two are mixed.
- C++ in this mode.  It needs libc++ built against the system libc and
  weak symbols, which .6 files only have as DUPOK.
- Other architectures.  Their linkers need the same study first.
