; RUN: llc < %s -mtriple=aarch64-unknown-plan9-kencc -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -O0 -mtriple=aarch64-unknown-plan9-kencc -verify-machineinstrs | FileCheck --check-prefix=O0 %s

; The Plan 9 compilers' convention: a first argument that is an integer or a
; pointer in R0, the rest in 8-byte slots on the stack above the first one's,
; no register preserved.  The link register is at SP, stored by the
; instruction that allocates the frame, as 7l does it.

define i32 @args(i32 %a, i32 %b, double %c) {
; CHECK-LABEL: args:
; CHECK-DAG: ldr d{{[0-9]+}}, [sp, #24]
; CHECK-DAG: ldr w{{[0-9]+}}, [sp, #16]
; CHECK-DAG: w0
; CHECK: ret
  %s = add i32 %a, %b
  %i = fptosi double %c to i32
  %r = add i32 %s, %i
  ret i32 %r
}

; A first argument that is no integer leaves R0 alone.
define double @first(double %a, i32 %b) {
; CHECK-LABEL: first:
; CHECK-DAG: ldr d{{[0-9]+}}, [sp, #8]
; CHECK-DAG: ldr {{[sw][0-9]+}}, [sp, #16]
; CHECK: ret
  %d = sitofp i32 %b to double
  %r = fadd double %a, %d
  ret double %r
}

declare i32 @callee(i32, i32, double)

define i32 @call() {
; CHECK-LABEL: call:
; CHECK: str x30, [sp, #-32]!
; CHECK-DAG: mov w0, #1
; CHECK-DAG: str w{{[0-9]+}}, [sp, #16]
; CHECK-DAG: str x{{[0-9]+}}, [sp, #24]
; CHECK: bl callee
; CHECK-NEXT: ldr x30, [sp], #32
; CHECK-NEXT: ret
  %r = call i32 @callee(i32 1, i32 2, double 3.0)
  ret i32 %r
}

; A value that lives across a call goes to the stack.
define i32 @live(i32 %a) {
; CHECK-LABEL: live:
; CHECK: str w0, [sp, #[[SLOT:[0-9]+]]]
; CHECK: bl callee
; CHECK: ldr [[A:w[0-9]+]], [sp, #[[SLOT]]]
; CHECK: add w0, w0, [[A]]
; CHECK: ret
  %r = call i32 @callee(i32 1, i32 2, double 3.0)
  %s = add i32 %r, %a
  ret i32 %s
}

; No tail calls.
define i32 @tail(i32 %a, i32 %b, double %c) {
; CHECK-LABEL: tail:
; CHECK: bl callee
; CHECK: ret
  %r = tail call i32 @callee(i32 %a, i32 %b, double %c)
  ret i32 %r
}

; The most that one instruction allocates is 0xf0 bytes, and elf2obj drops
; unwind tables, so there are no directives for them.
; CHECK-LABEL: big:
; CHECK-NOT: .cfi_{{(def|adjust|offset|remember|restore)}}
; CHECK: sub sp, sp, #17, lsl #12
; CHECK: sub sp, sp, #{{[0-9]+}}
; CHECK-NEXT: str x30, [sp, #-240]!
; CHECK: bl two
; CHECK: ldr x30, [sp], #240
; CHECK: ret
define i64 @big(i64 %n) uwtable {
  %p = alloca [70000 x i8]
  %r = call i64 @two(ptr %p, i64 %n)
  ret i64 %r
}

; The frame pointer is SP at the function's entry.  Calls clobber it, so it is
; saved at SP around them, and what is reloaded after a call comes after that.
; CHECK-LABEL: reload:
; CHECK: str x30, [sp, #-[[#%u,F:]]]!
; CHECK: add x29, sp, #[[#F]]
; CHECK: str x29, [sp]
; CHECK: bl two
; CHECK-NEXT: ldr x29, [sp], #32
; CHECK: ldur x0, [x29,
; CHECK: bl use
; CHECK-NEXT: ldr x29, [sp], #16
; CHECK: sub sp, x29, #[[#F]]
; CHECK-NEXT: ldr x30, [sp], #[[#F]]
define void @reload(i64 %n) {
  %buf = alloca i8, i64 %n
  %p = call ptr @make(ptr %buf)
  %r = call i64 @two(ptr null, i64 2)
  call void @use(ptr %p)
  ret void
}
declare ptr @make(ptr)
declare i64 @two(ptr, i64)
declare void @use(ptr)

; The base pointer of a realigned frame is saved above the arguments.
; CHECK-LABEL: aligned:
; CHECK: add x29, sp,
; CHECK: and sp, x19, #0xffffffffffffffc0
; CHECK: mov x19, sp
; CHECK-DAG: str x29, [sp]
; CHECK-DAG: str x19, [sp, #32]
; CHECK: bl two
; CHECK-NEXT: ldr x19, [sp, #32]
; CHECK-NEXT: ldr x29, [sp], #48
define void @aligned(i64 %n) {
  %b = alloca [70 x i8], align 64
  %d = alloca i8, i64 %n
  %x = call i64 @two(ptr %b, i64 %n)
  %y = call i64 @two(ptr %d, i64 %x)
  ret void
}

; setjmp returns again, so its frame stays.
; CHECK-LABEL: twice:
; CHECK: str x29, [sp, #-16]!
; CHECK: bl setjmp
; CHECK-NEXT: ldr x29, [sp]
; CHECK-NOT: add sp
; CHECK: ret
define i32 @twice(i64 %n) {
  %d = alloca i8, i64 %n
  %p = call ptr @make(ptr %d)
  %r = call i32 @setjmp(ptr @env) returns_twice
  ret i32 %r
}
declare i32 @setjmp(ptr) returns_twice
@env = external global [2 x i64]

; Addresses come from ADR alone, which elf2obj has 7l do: no page, no global
; offset table, not even for a weak symbol, and no load relative to PC.
; CHECK-LABEL: address:
; CHECK-NOT: adrp
; CHECK-NOT: :got:
; CHECK-DAG: adr [[P:x[0-9]+]], env
; CHECK-DAG: ldr x{{[0-9]+}}, {{\[}}[[P]]{{\]}}
; CHECK-DAG: adr x{{[0-9]+}}, weak
; CHECK: ret
define i64 @address() {
  %a = load i64, ptr @env
  %c = icmp eq ptr @weak, null
  %z = zext i1 %c to i64
  %r = add i64 %a, %z
  ret i64 %r
}
@weak = extern_weak global i32

; A va_list is a pointer.
; CHECK-LABEL: vacopy:
; CHECK: ldr x[[A:[0-9]+]], [x{{[0-9]+}}]
; CHECK-NEXT: str x[[A]], [x0]
; CHECK-NEXT: ret
define void @vacopy(ptr %to, ptr %from) {
  call void @llvm.va_copy(ptr %to, ptr %from)
  ret void
}

; R26 to R28 belong to 7c's static base and the kernel.
; CHECK-LABEL: pressure:
; CHECK-NOT: {{[xw]2[678]}}
; CHECK: ret
define void @pressure(ptr %p) {
  %v = load volatile <32 x i64>, ptr %p
  %w = freeze <32 x i64> %v
  call void asm sideeffect "", "~{x0},~{x1},~{x2},~{x3},~{x4},~{x5},~{x6},~{x7},~{x8},~{x9},~{x10},~{x11},~{x12},~{x13},~{x14},~{x15}"()
  store volatile <32 x i64> %w, ptr %p
  ret void
}

; Nor are there page addresses for constants without optimization.
; O0-NOT: adrp
; O0-LABEL: constant:
; O0-NOT: adrp
; O0: fmov d{{[0-9]+}}, x{{[0-9]+}}
; O0: ret
define double @constant(double %a) {
  %r = fmul double %a, 0x3FB999999999999A
  ret double %r
}

; A bool on the stack is a byte.
; CHECK-LABEL: flag:
; CHECK: ldrb w{{[0-9]+}}, [sp, #16]
; CHECK: ret
define i32 @flag(i32 %a, i1 %b) {
  %r = select i1 %b, i32 %a, i32 7
  ret i32 %r
}

; Variables stay apart.
; CHECK-LABEL: apart:
; CHECK-DAG: adr x{{[0-9]+}}, one
; CHECK-DAG: adr x{{[0-9]+}}, two2
; CHECK: ret
; CHECK-NOT: MergedGlobals
define void @apart(i32 %a) {
  store i32 %a, ptr @one
  store i32 %a, ptr @two2
  ret void
}
@one = global i32 0
@two2 = global i32 0
