; RUN: llc < %s -mtriple=x86_64-unknown-plan9-kencc -code-model=kernel | FileCheck %s

; The Plan 9 compilers' convention: the first integer in BP, the rest in
; 8-byte slots on the stack above the first one's, no register preserved.

define i32 @args(i32 %a, i32 %b, double %c) {
; CHECK-LABEL: args:
; CHECK-DAG: 16(%rsp)
; CHECK-DAG: 24(%rsp)
; CHECK-DAG: %ebp
; CHECK: retq
  %s = add i32 %a, %b
  %i = fptosi double %c to i32
  %r = add i32 %s, %i
  ret i32 %r
}

declare i32 @callee(i32, i32, double)

define i32 @call() {
; CHECK-LABEL: call:
; CHECK-NOT: push
; CHECK: subq
; CHECK-DAG: movl $1, %ebp
; CHECK-DAG: movl $2, 8(%rsp)
; CHECK-DAG: 16(%rsp)
; CHECK: callq callee
; CHECK: addq
; CHECK: retq
  %r = call i32 @callee(i32 1, i32 2, double 3.0)
  ret i32 %r
}

; A value that lives across a call goes to the stack.
define i32 @live(i32 %a) {
; CHECK-LABEL: live:
; CHECK-NOT: push
; CHECK: movl %ebp, [[SLOT:[0-9]*]](%rsp)
; CHECK: callq callee
; CHECK: addl [[SLOT]](%rsp), %eax
; CHECK: retq
  %r = call i32 @callee(i32 1, i32 2, double 3.0)
  %s = add i32 %r, %a
  ret i32 %s
}

; No tail calls.
define i32 @tail(i32 %a, i32 %b, double %c) {
; CHECK-LABEL: tail:
; CHECK: callq callee
; CHECK: retq
  %r = tail call i32 @callee(i32 %a, i32 %b, double %c)
  ret i32 %r
}

; elf2obj drops unwind tables, so there are no directives for them.
; CHECK-LABEL: unwind:
; CHECK-NOT: .cfi_{{(def|adjust|offset|remember|restore)}}
; CHECK: retq
define i64 @unwind(i64 %n) uwtable {
  %p = alloca [64 x i8]
  %r = call i64 @unwind2(ptr %p, i64 %n)
  ret i64 %r
}
declare i64 @unwind2(ptr, i64)

; RUN: llc < %s -O0 -mtriple=x86_64-unknown-plan9-kencc -code-model=kernel | FileCheck --check-prefix=O0 %s

; A function that addresses its frame through BX saves it around calls.  What
; the register allocator reloads after a call comes after the restore too.
; O0-LABEL: reload:
; O0: callq two
; O0-NEXT: addq ${{[0-9]+}}, %rsp
; O0-NEXT: popq %rbx
; O0: (%rbx), %rbp
; O0: callq use
define void @reload(i64 %n) {
  %buf = alloca i8, i64 %n
  %p = call ptr @make(ptr %buf)
  %r = call i64 @two(i64 1, i64 2)
  call void @use(ptr %p)
  ret void
}
declare ptr @make(ptr)
declare i64 @two(i64, i64)
declare void @use(ptr)

; A va_list is a pointer.
; CHECK-LABEL: vacopy:
; CHECK: movq (%{{[a-z0-9]+}}), %[[A:[a-z0-9]+]]
; CHECK-NEXT: movq %[[A]], (%{{[a-z0-9]+}})
; CHECK-NEXT: retq
define void @vacopy(ptr %to, ptr %from) {
  call void @llvm.va_copy(ptr %to, ptr %from)
  ret void
}
