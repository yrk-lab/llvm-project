// Exceptions, with 6c's functions between throw and catch, and from
// several threads.  Prints ok or FAIL per check.
#include <u.h>
#include <libc.h>

#include <any>
#include <exception>
#include <filesystem>
#include <functional>
#include <future>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

extern "C" int cthrough(int (*)(int), int);

static int failed;

static void check(const char *name, bool ok) {
  print("%s %s\n", ok ? "ok" : "FAIL", name);
  if (!ok)
    failed++;
}

static std::string trace;

struct Noisy {
  const char *name;
  Noisy(const char *n) : name(n) { trace += std::string("+") + name; }
  ~Noisy() { trace += std::string("-") + name; }
};

struct Base {
  virtual ~Base() {}
  virtual int id() const { return 1; }
};
struct Derived : Base {
  int n;
  Derived(int n) : n(n) {}
  int id() const override { return n; }
};

[[gnu::noinline]] static int thrower(int n) {
  Noisy a("a");
  switch (n) {
  case 0: return 0;
  case 1: throw 42;
  case 2: throw Derived(7);
  case 3: throw std::runtime_error("three");
  case 4: throw "text";
  case 5: throw 2.5;
  case 6: throw nullptr;
  case 7: throw 1LL << 40;
  case 8: throw &failed;
  }
  return -1;
}

static std::string catcher(int n) {
  Noisy b("b");
  try {
    Noisy c("c");
    thrower(n);
    return "none";
  } catch (int i) {
    return "int " + std::to_string(i);
  } catch (const Base &b) {
    return "Base " + std::to_string(b.id());
  } catch (const std::exception &e) {
    return e.what();
  } catch (const char *s) {
    return s ? s : "null";
  } catch (double d) {
    return "double " + std::to_string(d);
  } catch (void *) {
    return "pointer";
  } catch (...) {
    return "other";
  }
}

static void kinds() {
  const char *want[] = {"none",  "int 42",          "Base 7",  "three",
                        "text",  "double 2.500000", "null",   "other",
                        "pointer"};
  bool ok = true;
  for (int i = 0; i < 9; i++)
    ok &= catcher(i) == want[i];
  check("kinds of exception", ok);
  trace = "";
  catcher(1);
  check("order of destruction", trace == "+b+c+a-a-c-b");
}

// Everything that lives across the calls has to survive the jump.
[[gnu::noinline]] static bool locals(int a, double b, const std::string &s,
                                     vlong c) {
  double d = b * 2;
  vlong e = c + a;
  int steps = 0;
  char vla[a];
  memset(vla, 'x', a);
  for (int i = 1; i < 8; i++) {
    int before = steps;
    try {
      steps = before + 1;
      thrower(i);
      steps = -1000;
    } catch (...) {
      steps += i;
    }
    char *more = static_cast<char *>(__builtin_alloca(100));
    memset(more, i, 100);
  }
  return steps == 7 + 28 && d == b * 2 && e == c + a && s == "locals" &&
         vla[a - 1] == 'x';
}

static void rethrow() {
  int n = 0;
  try {
    try {
      thrower(3);
    } catch (std::exception &e) {
      n++;
      throw;
    }
  } catch (std::runtime_error &e) {
    n += e.what() == std::string("three") ? 10 : 0;
  }
  check("rethrow", n == 11);

  n = 0;
  try {
    try {
      thrower(1);
    } catch (int) {
      try {
        thrower(2);
      } catch (Base &b) {
        n += b.id();
      }
      n += std::current_exception() != nullptr ? 100 : 0;
      throw std::string("new");
    }
  } catch (std::string &s) {
    n += s == "new" ? 1000 : 0;
  }
  check("throw while handling", n == 1107);

  std::exception_ptr p;
  try {
    thrower(2);
  } catch (...) {
    p = std::current_exception();
  }
  n = 0;
  for (int i = 0; i < 2; i++)
    try {
      std::rethrow_exception(p);
    } catch (Derived &d) {
      n += d.n;
    }
  check("exception_ptr", n == 14);

  n = 0;
  try {
    try {
      thrower(3);
    } catch (...) {
      std::throw_with_nested(std::logic_error("outer"));
    }
  } catch (std::exception &e) {
    try {
      std::rethrow_if_nested(e);
    } catch (std::exception &in) {
      n = std::string(e.what()) == "outer" && std::string(in.what()) == "three";
    }
  }
  check("nested_exception", n == 1);
}

struct Part {
  static int alive, made;
  Part() {
    if (++made == 4)
      throw made;
    alive++;
  }
  ~Part() { alive--; }
};
int Part::alive, Part::made;

struct Whole {
  Noisy n;
  Part parts[8];
  Whole() try : n("w") {
  } catch (int i) {
    trace += "=" + std::to_string(i);
  }
};

struct Counts {
  int seen;
  ~Counts() {
    seen = std::uncaught_exceptions();
    try {
      thrower(1);
    } catch (int) {
      trace += "/" + std::to_string(seen);
    }
  }
};

static void construction() {
  trace = "";
  int got = 0;
  try {
    Whole w;
  } catch (int i) {
    got = i;
  }
  check("constructor's try block", got == 4 && trace == "+w-w=4");
  check("half an array", Part::alive == 0);
  Part::made = 0;
  got = 0;
  try {
    delete new Whole;
  } catch (int i) {
    got = i;
  }
  check("new that throws", got == 4 && Part::alive == 0);

  trace = "";
  try {
    Counts c;
    throw 1;
  } catch (int) {
  }
  check("try in a destructor, unwinding",
        trace.find("/1") != std::string::npos && !std::uncaught_exceptions());
}

static int compares;
static int compare(const void *a, const void *b) {
  Noisy n("q");
  if (++compares == 5)
    throw std::out_of_range("compare");
  return *static_cast<const int *>(a) - *static_cast<const int *>(b);
}

static void through() {
  int r = 0;
  double keep = compares + 1.5;
  try {
    r = cthrough([](int n) { return cthrough(thrower, n - 10); }, 4);
  } catch (std::string &) {
  } catch (int) {
    r = 1;
  } catch (...) {
    r = 2;
  }
  // 4 + 5 - 10 + 5 is thrower's 4
  check("through 6c's functions", r == 2 && keep == 1.5);
  int a[] = {9, 8, 7, 6, 5, 4, 3, 2, 1};
  bool ok = false;
  try {
    qsort(a, nelem(a), sizeof a[0], compare);
  } catch (std::out_of_range &) {
    ok = true;
  }
  check("through libc's qsort", ok && compares == 5);
}

template <class E, class F> static bool throws(F f) {
  try {
    f();
  } catch (E &) {
    return true;
  } catch (...) {
  }
  return false;
}

static void library() {
  check("vector::at", throws<std::out_of_range>(
                          [] { (void)std::vector<int>(3).at(3); }));
  check("stoi", throws<std::invalid_argument>([] { (void)std::stoi("x"); }) &&
                    throws<std::out_of_range>([] { (void)std::stoi("99999999999"); }));
  check("bad_alloc", throws<std::bad_alloc>([] {
          volatile uvlong n = 1ULL << 40;
          delete[] new char[n];
        }));
  check("bad_cast", throws<std::bad_cast>([] {
          Base b;
          (void)dynamic_cast<Derived &>(b);
        }));
  check("bad_any_cast", throws<std::bad_any_cast>([] {
          (void)std::any_cast<int>(std::any(1.5));
        }));
  check("bad_function_call",
        throws<std::bad_function_call>([] { std::function<void()>()(); }));
  check("filesystem_error", throws<std::filesystem::filesystem_error>([] {
          (void)std::filesystem::file_size("/nonexistent/file");
        }));
}

static void threads() {
  auto f = std::async(std::launch::async, [] {
    thrower(3);
    return 1;
  });
  std::string got;
  try {
    (void)f.get();
  } catch (std::exception &e) {
    got = e.what();
  }
  check("out of a future", got == "three");

  int sums[8] = {};
  {
    std::vector<std::thread> ts;
    for (int i = 0; i < 8; i++)
      ts.emplace_back([i, &sums] {
        for (int n = 0; n < 2000; n++)
          try {
            try {
              throw std::vector<int>(10, i);
            } catch (std::vector<int> &v) {
              if (n % 2)
                throw v[9];
              sums[i] += v[9];
            }
          } catch (int v) {
            sums[i] += v;
          }
      });
    for (auto &t : ts)
      t.join();
  }
  bool ok = true;
  for (int i = 0; i < 8; i++)
    ok &= sums[i] == 2000 * i;
  check("eight threads at once", ok);
}

static void many() {
  uintptr low = ~0ULL, high = 0;
  for (int i = 0; i < 100000; i++)
    try {
      std::unique_ptr<int> p(new int(i));
      throw p.get() != nullptr;
    } catch (bool) {
      int here;
      uintptr at = reinterpret_cast<uintptr>(&here);
      low = at < low ? at : low;
      high = at > high ? at : high;
    }
  check("the stack stays where it is", low == high);
}

// An exception over 4 GB: its address must come through whole.
struct Big {
  char fill[48 << 20];
};
static void far() {
  void *hog[6];
  for (auto &h : hog)
    h = malloc(1000 << 20); // never touched
  bool ok = false;
  try {
    throw Big();
  } catch (Big &b) {
    ok = reinterpret_cast<uintptr>(&b) >> 32 != 0;
    b.fill[sizeof b - 1] = 1;
  }
  for (auto &h : hog)
    free(h);
  check("exception over 4 GB", ok);
}

static int early() {
  try {
    thrower(1);
  } catch (int n) {
    return n;
  }
  return 0;
}
static int before = early();

int main() {
  check("before main", before == 42);
  kinds();
  check("locals", locals(300, 1.25, "locals", 1LL << 40));
  rethrow();
  construction();
  through();
  library();
  threads();
  many();
  far();
  if (failed)
    exits("failed");
  print("all ok\n");
  return 0;
}
