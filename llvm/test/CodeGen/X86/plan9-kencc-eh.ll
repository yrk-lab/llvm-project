; RUN: llc < %s -mtriple=x86_64-unknown-plan9-kencc -code-model=kernel -exception-model=sjlj | FileCheck %s
; RUN: llc < %s -O0 -mtriple=x86_64-unknown-plan9-kencc -code-model=kernel -exception-model=sjlj | FileCheck %s

; Exceptions by setjmp and longjmp: BX, the frame pointer, and an absolute
; address in the function context, whose data is a pointer wide, and BX is
; restored after a call that may throw, as after any other.

; CHECK-LABEL: f:
; CHECK: movq %rsp, %rbx
; CHECK: movq $GCC_except_table0, -[[#%u,L:]](%rbx)
; CHECK: movq {{.*}}, -[[#L-8]](%rbx)
; CHECK: movq $.LBB0_{{[0-9]+}}, -[[#L-16]](%rbx)
; CHECK: callq _Unwind_SjLj_Register
; CHECK: pushq %rbx
; CHECK: callq g
; CHECK: popq %rbx
; CHECK: jmpq *.LJTI0_0(,%r{{.*}},8)
define i32 @f() personality ptr @__gxx_personality_sj0 {
entry:
  invoke void @g() to label %done unwind label %lpad
lpad:
  %e = landingpad { ptr, i32 } catch ptr null
  %p = extractvalue { ptr, i32 } %e, 0
  %q = call ptr @__cxa_begin_catch(ptr %p)
  call void @__cxa_end_catch()
  ret i32 1
done:
  ret i32 0
}
declare void @g()
declare i32 @__gxx_personality_sj0(...)
declare ptr @__cxa_begin_catch(ptr)
declare void @__cxa_end_catch()

; CHECK-LABEL: jump:
; CHECK-DAG: movq (%rbp), %rbx
; CHECK-DAG: movq 8(%rbp), [[PC:%r[a-z0-9]+]]
; CHECK: movq 16(%rbp), %rsp
; CHECK-NEXT: jmpq *[[PC]]
define void @jump(ptr %b) noreturn {
  call void @llvm.eh.sjlj.longjmp(ptr %b)
  unreachable
}
declare void @llvm.eh.sjlj.longjmp(ptr)

; The frame pointer's own uses after a call wait for its restore.
; CHECK-LABEL: frame:
; CHECK: pushq %rbx
; CHECK: callq g
; CHECK-NEXT: popq %rbx
; CHECK: movq {{%rbx|%rax}}, {{.*}}
define void @frame(ptr %p) {
  call void @g()
  %f = call ptr @llvm.frameaddress(i32 0)
  store ptr %f, ptr @where
  store ptr %f, ptr @there
  ret void
}
@where = global ptr null
@there = global ptr null
declare ptr @llvm.frameaddress(i32)
