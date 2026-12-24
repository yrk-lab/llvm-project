; RUN: llc < %s -mtriple=aarch64-unknown-plan9-kencc -exception-model=sjlj -verify-machineinstrs | FileCheck %s
; RUN: llc < %s -O0 -mtriple=aarch64-unknown-plan9-kencc -exception-model=sjlj -verify-machineinstrs | FileCheck %s

; Exceptions by setjmp and longjmp: the frame pointer, SP and the address to
; go on at are in the function context, whose data is a pointer wide.

; CHECK-LABEL: f:
; CHECK: add x29, sp, #[[#]]
; CHECK-DAG: adr [[TAB:x[0-9]+]], GCC_except_table0
; CHECK-DAG: st{{u?}}r [[TAB]], [x29, #-[[#%u,L:]]]
; CHECK-DAG: {{st(u)?r x29, \[x29, #-|mov x[0-9]+, x29}}
; CHECK-DAG: adr [[TO:x[0-9]+]], [[DISPATCH:.LBB0_[0-9]+]]
; CHECK-DAG: st{{u?}}r [[TO]], [x29, #-[[#]]]
; CHECK: bl _Unwind_SjLj_Register
; CHECK: str x29, [sp
; CHECK-NEXT: bl g
; CHECK-NEXT: ldr x29, [sp
; CHECK-DAG: bl __cxa_begin_catch
; CHECK-DAG: [[DISPATCH]]:
; CHECK-DAG: adr x{{[0-9]+}}, .LJTI0_0
; CHECK-DAG: br x{{[0-9]+}}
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

; Only the frame pointer and SP come back from a throw, so the dispatch block
; works out the base pointer again.
; CHECK-LABEL: realigned:
; CHECK: add x29, sp, #[[#%u,F:]]
; CHECK: adr {{x[0-9]+}}, [[DISPATCH:.LBB1_[0-9]+]]
; CHECK: [[DISPATCH]]:
; CHECK-NEXT: sub x19, x29, #[[#F]]
; CHECK: and x19, x19, #0xffffffffffffffc0
; CHECK: br x{{[0-9]+}}
define i32 @realigned(i64 %n) personality ptr @__gxx_personality_sj0 {
entry:
  %b = alloca [70 x i8], align 64
  %d = alloca i8, i64 %n
  call void @use(ptr %d)
  invoke void @g() to label %done unwind label %lpad
lpad:
  %e = landingpad { ptr, i32 } catch ptr null
  %p = extractvalue { ptr, i32 } %e, 0
  %q = call ptr @__cxa_begin_catch(ptr %p)
  call void @use(ptr %b)
  call void @__cxa_end_catch()
  ret i32 1
done:
  ret i32 0
}
declare void @use(ptr)

; CHECK-LABEL: jump:
; CHECK-DAG: ldr x29, [x0]
; CHECK-DAG: ldr [[PC:x[0-9]+]], [x0, #8]
; CHECK-DAG: ldr [[SP:x[0-9]+]], [x0, #16]
; CHECK: mov sp, [[SP]]
; CHECK-NEXT: br [[PC]]
define void @jump(ptr %b) noreturn {
  call void @llvm.eh.sjlj.longjmp(ptr %b)
  unreachable
}
declare void @llvm.eh.sjlj.longjmp(ptr)

; Catch tables hold plain addresses.
; CHECK-LABEL: typed:
; CHECK: GCC_except_table{{[0-9]+}}:
; CHECK: .byte 0 {{.*}}@TType Encoding = absptr
; CHECK: .xword type
define i32 @typed() personality ptr @__gxx_personality_sj0 {
entry:
  invoke void @g() to label %done unwind label %lpad
lpad:
  %e = landingpad { ptr, i32 } catch ptr @type
  %p = extractvalue { ptr, i32 } %e, 0
  %q = call ptr @__cxa_begin_catch(ptr %p)
  call void @__cxa_end_catch()
  ret i32 1
done:
  ret i32 0
}
@type = external global i8
