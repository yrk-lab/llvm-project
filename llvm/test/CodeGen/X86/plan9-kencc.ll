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
