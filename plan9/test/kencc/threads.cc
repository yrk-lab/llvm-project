// std::thread, mutexes, condition variables, atomics, thread_local and
// function-local statics.  Prints ok or FAIL per check.
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <future>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

static int failed;

static void check(const char *name, bool ok) {
  std::printf("%s %s\n", ok ? "ok" : "FAIL", name);
  if (!ok)
    failed++;
}

static std::atomic<int> made, gone;
struct Slow {
  int v = 42;
  Slow() { made++; std::this_thread::sleep_for(std::chrono::milliseconds(20)); }
};
static int once() { static Slow s; return s.v; }

struct Local {
  int n = 0;
  ~Local() { gone++; }
};
static thread_local Local local;

int main() {
  std::vector<std::thread> t;
  std::mutex mu;
  int sum = 0;
  std::atomic<int> locals{0}, statics{0};
  for (int i = 0; i < 8; i++)
    t.emplace_back([&, i] {
      for (int j = 0; j < 1000; j++) {
        std::lock_guard<std::mutex> g(mu);
        sum += i;
        local.n++;
      }
      locals += local.n == 1000;
      statics += once();
    });
  for (auto &x : t)
    x.join();
  check("mutex", sum == 28000);
  check("thread_local", locals == 8);
  check("thread_local destructors", gone == 8);
  check("one static", made == 1 && statics == 8 * 42);

  std::condition_variable cv;
  bool ready = false, seen = false;
  std::thread w([&] {
    std::unique_lock<std::mutex> l(mu);
    cv.wait(l, [&] { return ready; });
    seen = true;
  });
  {
    std::lock_guard<std::mutex> g(mu);
    ready = true;
  }
  cv.notify_one();
  w.join();
  check("condition variable", seen);

  auto f = std::async(std::launch::async, [] { return std::string("future"); });
  check("async", f.get() == "future");

  std::unique_lock<std::mutex> l(mu);
  auto r = cv.wait_for(l, std::chrono::milliseconds(50));
  check("timeout", r == std::cv_status::timeout);
  std::puts(failed ? "failed" : "all ok");
  return failed != 0;
}
