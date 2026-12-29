// The Plan 9 compilers' linkers take no jump to another function, so a
// coroutine's transfer to another is an ordinary call there.
// RUN: %clang_cc1 -triple x86_64-unknown-plan9-kencc -std=c++20 -O1 -S %s -o /dev/null
// RUN: %clang_cc1 -triple x86_64-unknown-plan9-kencc -std=c++20 -O1 -emit-llvm %s -o - | FileCheck %s
// RUN: %clang_cc1 -triple aarch64-unknown-plan9-kencc -std=c++20 -O1 -S %s -o /dev/null
// RUN: %clang_cc1 -triple aarch64-unknown-plan9-kencc -std=c++20 -O1 -emit-llvm %s -o - | FileCheck %s

#include "Inputs/coroutine.h"

struct Task {
  struct promise_type {
    std::coroutine_handle<> next;
    Task get_return_object() { return {std::coroutine_handle<promise_type>::from_promise(*this)}; }
    std::suspend_always initial_suspend() { return {}; }
    struct Final {
      bool await_ready() noexcept { return false; }
      std::coroutine_handle<> await_suspend(std::coroutine_handle<promise_type> h) noexcept { return h.promise().next; }
      void await_resume() noexcept {}
    };
    Final final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() {}
  };
  std::coroutine_handle<promise_type> h;
};

void work();

// CHECK-LABEL: define {{.*}} @_Z4taskv.resume(
// CHECK-NOT: musttail
// CHECK: ret void
Task task() {
  work();
  co_return;
}
