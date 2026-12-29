; RUN: llc -mtriple=aarch64-unknown-plan9-kencc -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -O0 -mtriple=aarch64-unknown-plan9-kencc -verify-machineinstrs < %s -o /dev/null

; A function that follows ARM's procedure call standard on Plan 9 takes its
; arguments in registers and saves the ones the standard preserves, since 7c's
; functions preserve none.  X28 is what 7c's code finds its data from: set it
; once it is saved.

declare i64 @kencc(i64, i64)

; CHECK-LABEL: aapcs:
; CHECK: str x30, [sp, #-[[#%u,F:]]]!
; CHECK-DAG: str x19, [sp, #[[#A:]]]
; CHECK-DAG: str x28, [sp, #[[#B:]]]
; CHECK: adr x28, setSB
; CHECK: str x1, [sp, #16]
; CHECK: bl kencc
; CHECK-DAG: ldr x28, [sp, #[[#B]]]
; CHECK: ldr x30, [sp], #[[#F]]
; CHECK: ret
define arm_aapcscc i64 @aapcs(i64 %a, i64 %b) {
  %r = call i64 @kencc(i64 %a, i64 %b)
  %s = add i64 %r, %b
  ret i64 %s
}

; CHECK-LABEL: leaf:
; CHECK-NOT: x28
; CHECK-NOT: sp
; CHECK: ret
define arm_aapcscc double @leaf(i64 %a, double %b) {
  %d = sitofp i64 %a to double
  %s = fadd double %d, %b
  ret double %s
}

; CHECK-LABEL: toaapcs:
; CHECK: mov w1, #2
; CHECK: bl aapcs
; CHECK-NOT: x28
; CHECK: ret
define i64 @toaapcs(i64 %a) {
  %r = call arm_aapcscc i64 @aapcs(i64 %a, i64 2)
  ret i64 %r
}

declare arm_aapcscc i64 @many(i64, i64, i64, i64, i64, i64, i64, i64, i64)

; The ninth argument goes to the lowest word, where 7l's frames have the link
; register.
; CHECK-LABEL: stackarg:
; CHECK: add x29, sp, #
; CHECK: str x{{[0-9]+}}, [sp, #-16]!
; CHECK: bl many
; CHECK: sub sp, x29, #
; CHECK: ldr x30, [sp], #
define i64 @stackarg(i64 %a) {
  %r = call arm_aapcscc i64 @many(i64 %a, i64 2, i64 3, i64 4, i64 5, i64 6, i64 7, i64 8, i64 9)
  ret i64 %r
}

; An address is an offset from X28 once 7l has seen it: nothing moves it above
; where X28 is set, or below where it is restored.
@table = external global [64 x i64]

; CHECK-LABEL: data:
; CHECK-NOT: table
; CHECK: str x28, [sp, #[[#C:]]]
; CHECK-NOT: table
; CHECK: adr x28, setSB
; CHECK: adr x{{[0-9]+}}, table
; CHECK: bl kencc
; CHECK: adr x{{[0-9]+}}, table
; CHECK: ldr x28, [sp, #[[#C]]]
; CHECK-NOT: adr
; CHECK: ret
define arm_aapcscc i64 @data(i64 %a, i64 %b) {
  %p = getelementptr [64 x i64], ptr @table, i64 0, i64 %a
  %v = load i64, ptr %p
  %r = call i64 @kencc(i64 %v, i64 %b)
  %w = load i64, ptr @table
  %s = add i64 %r, %w
  ret i64 %s
}
