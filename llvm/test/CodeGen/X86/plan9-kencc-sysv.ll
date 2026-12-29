; RUN: llc -mtriple=x86_64-unknown-plan9-kencc < %s | FileCheck %s

; A System V function on Plan 9 takes its arguments in registers and saves
; the registers System V preserves, since 6c's functions preserve none.

declare i64 @kencc(i64, i64)

; CHECK-LABEL: sysv:
; CHECK: pushq %rbp
; CHECK: pushq %rbx
; CHECK: movq %rdi, %rbp
; CHECK: callq kencc
; CHECK: popq %rbx
; CHECK: popq %rbp
define x86_64_sysvcc i64 @sysv(i64 %a, i64 %b) {
  %r = call i64 @kencc(i64 %a, i64 %b)
  %s = add i64 %r, %b
  ret i64 %s
}

; CHECK-LABEL: tosysv:
; CHECK-DAG: movq %rbp, %rdi
; CHECK-DAG: movl $2, %esi
; CHECK: callq sysv
define i64 @tosysv(i64 %a) {
  %r = call x86_64_sysvcc i64 @sysv(i64 %a, i64 2)
  ret i64 %r
}
