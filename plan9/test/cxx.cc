// C++ through libc++ and libc++abi on APE: what LLVM leans on.
// Prints "ok name" per check; exits 1 if anything failed.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

static int failed;

static void check(const char *name, bool ok) {
  std::printf("%s %s\n", ok ? "ok" : "FAIL", name);
  if (!ok)
    failed++;
}

struct Shape {
  virtual ~Shape() = default;
  virtual int sides() const = 0;
};
struct Tri : Shape {
  int sides() const override { return 3; }
};
struct Sq : Shape {
  int sides() const override { return 4; }
};

static int constructed;
struct Global {
  Global() { constructed = 42; }
};
static Global global;

thread_local int tls = 7;

// The Itanium ABI tells a virtual member pointer by bit 0, so member
// functions must be at even addresses (6l does not align functions;
// a translated program once called a non-virtual one through its
// vtable).  Many small ones, so some would fall on odd addresses.
struct Many {
  int v = 1;
  __attribute__((noinline)) int f0() { return v + 0; }
  __attribute__((noinline)) int f1() { return v + 1; }
  __attribute__((noinline)) int f2() { return v + 2; }
  __attribute__((noinline)) int f3() { return v + 3; }
  __attribute__((noinline)) int f4() { return v + 4; }
  __attribute__((noinline)) int f5() { return v + 5; }
  virtual int g() { return 100; }
};

struct alignas(64) Wide {
  char c[64];
};

int main() {
  check("static constructor", constructed == 42);

  std::vector<std::unique_ptr<Shape>> v;
  for (int i = 0; i < 10; i++)
    v.push_back(i % 2 ? std::unique_ptr<Shape>(new Tri)
                      : std::unique_ptr<Shape>(new Sq));
  int n = 0;
  for (auto &s : v)
    n += s->sides();
  check("virtual calls", n == 35);
  check("dynamic_cast", dynamic_cast<Tri *>(v[1].get()) != nullptr &&
                            dynamic_cast<Tri *>(v[0].get()) == nullptr);

  std::vector<int> w{5, 3, 9, 1, 7};
  std::sort(w.begin(), w.end());
  check("sort", w == std::vector<int>({1, 3, 5, 7, 9}));

  std::map<std::string, int> m;
  std::unordered_map<std::string, int> u;
  for (int i = 0; i < 1000; i++) {
    m[std::to_string(i)] = i;
    u[std::to_string(i)] = i * 2;
  }
  check("map", m.size() == 1000 && m["500"] == 500);
  check("unordered_map", u.size() == 1000 && u["999"] == 1998);

  std::ostringstream os;
  os << "x=" << 42 << " y=" << 2.5 << ' ' << std::hex << 255;
  check("ostringstream", os.str() == "x=42 y=2.5 ff");
  std::istringstream is("17 3.25 word");
  int a;
  double d;
  std::string s;
  is >> a >> d >> s;
  check("istringstream", a == 17 && d == 3.25 && s == "word");

  std::mutex mu;
  {
    std::lock_guard<std::mutex> g(mu);
    check("mutex", true);
  }

  auto t0 = std::chrono::steady_clock::now();
  auto t1 = std::chrono::steady_clock::now();
  check("steady_clock", t1 >= t0);

  check("thread_local", tls == 7);
  tls = 8;
  check("thread_local write", tls == 8);

  auto *wp = new Wide;
  check("aligned new", ((unsigned long long)wp & 63) == 0);
  delete wp;

  std::string big(1 << 20, 'a');
  big += "b";
  check("big string", big.size() == (1u << 20) + 1 && big.back() == 'b');

  int (Many::*pm[])() = {&Many::f0, &Many::f1, &Many::f2, &Many::f3,
                         &Many::f4, &Many::f5, &Many::g};
  Many many;
  int sum = 0;
  for (auto p : pm)
    sum += (many.*p)();
  check("member function pointers", sum == 21 + 100);

  if (failed) {
    std::printf("%d failed\n", failed);
    return 1;
  }
  std::printf("all ok\n");
  return 0;
}
