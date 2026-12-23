// Where C++ code and Plan 9's libc see things differently; a check for each.
// With compat2.cc.  Prints ok or FAIL per check.
#include <u.h>
#include <libc.h>
#include <draw.h>

#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <limits>
#include <memory>
#include <new>
#include <random>
#include <string>
#include <sys/random.h>
#include <sys/stat.h>
#include <type_traits>
#include "compat.h"

static int failed;
static int made_up() { return 6; }

static void check(const char *name, bool ok) {
  std::printf("%s %s\n", ok ? "ok" : "FAIL", name);
  if (!ok)
    failed++;
}

static volatile double zero;
static volatile size_t huge = (size_t(1) << 32) + 16;

// no code at all for this one's body, but it has to be there
template <class T> T never() { __builtin_unreachable(); }

// a class that points into itself has to be passed by address
struct Inside {
  int n;
  int *p;
  Inside(int n) : n(n), p(&this->n) {}
  Inside(const Inside &o) : n(o.n), p(&n) {}
};
[[gnu::noinline]] static bool inside(int a, Inside x, Inside y, int b) {
  return x.p == &x.n && y.p == &y.n && *x.p + *y.p == a + b;
}

// a va_list is one word, and va_copy copies no more
static int twice(int n, ...) {
  struct {
    va_list ap;
    uvlong guard[2];
  } s = {{}, {1, 2}};
  va_list ap;
  int sum = 0;
  va_start(ap, n);
  va_copy(s.ap, ap);
  for (int i = 0; i < n; i++)
    sum += va_arg(ap, int);
  for (int i = 0; i < n; i++)
    sum += va_arg(s.ap, int);
  va_end(ap);
  return s.guard[0] == 1 && s.guard[1] == 2 ? sum : -1;
}

// malloc aligns to 8 bytes, so nothing may count on 16
struct Big {
  char c;
  __int128 n[2];
};

static void language() {
  bool big = alignof(Big) == 8;
  for (int i = 1; i < 64; i += 8) {
    std::unique_ptr<char[]> gap(new char[i]);
    auto w = std::make_shared<Big>();
    w->n[1] = i;
    big = big && w->n[0] == 0 && w->n[1] == i;
  }
  check("__int128 from new", big);
  check("va_copy", twice(3, 1, 2, 3) == 12);
  Inside five(5);
  check("classes by value", inside(4, five, Inside(6), 7));
  int (*volatile fn)() = zero == 0 ? made_up : never<int>;
  check("functions without code", fn() == 6);
  Image *none = nil;
  check("nil is any pointer", none == nil);
  check("string is 24 bytes", sizeof(std::string) == 24);
  static_assert(sizeof(long) == 4 && sizeof(wchar_t) == 4);
  static_assert(sizeof(size_t) == 8);
  check("inline functions are one", &shared<int>() == other_shared());
  shared<int>()++;
  check("inline variables are one", other_value() == 1);
  check("vtable and typeinfo are one", other_is_derived(make_derived()));
  volatile __int128 wide = __int128(1) << 100;
  check("__int128", wide / 3 % 1000 == 125 && uvlong(wide >> 64) == 1ULL << 36);
  long double ld = 0.1L;
  check("long double is double", sizeof ld == 8 && ld == 0.1);
}

static void floating() {
  check("1/0 is infinity", std::isinf(1 / zero));
  check("0/0 is NaN", std::isnan(zero / zero));
  volatile double big = std::numeric_limits<double>::max();
  check("overflow is infinity", std::isinf(big * 10));
}

static void memory() {
  // libc's malloc takes 32 bits of the size
  check("malloc over 4 GB", std::malloc(huge) == nullptr);
  void *p = std::malloc(16);
  check("realloc over 4 GB", std::realloc(p, huge) == nullptr);
  std::free(p);
  check("calloc overflow", std::calloc(huge, size_t(1) << 32) == nullptr);
  check("new over 4 GB", new (std::nothrow) char[huge] == nullptr);
  p = ::operator new(100, std::align_val_t(256));
  check("aligned new", (uintptr)p % 256 == 0);
  ::operator delete(p, std::align_val_t(256));
}

static void libc() {
  static_assert(std::is_same_v<decltype(strlen("")), size_t>);
  const char *s = "a/b";
  check("const strchr", strchr(s, '/') == s + 1);
  check("time", time(nullptr) > 1000000000);
  time_t t = 86400;
  struct tm *iso = gmtime(&t);
  Tm *nat = gmtime(86400L);
  check("both gmtimes", iso->tm_mday == 2 && nat->mday == 2);
  struct stat st;
  uchar buf[512];
  check("both stats", stat("/dev", &st) == 0 && S_ISDIR(st.st_mode) &&
                          stat(const_cast<char *>("/dev"), buf, sizeof buf) > 0);
  errno = 0;
  check("remove sets errno", remove("/tmp/no-such-file") < 0 && errno == ENOENT);
  errno = 0;
  check("strtol sets ERANGE",
        std::strtol("99999999999", nullptr, 10) == LONG_MAX && errno == ERANGE);
  char b[40];
  std::snprintf(b, sizeof b, "%zu %lld %5.2f %s", size_t(7), -1LL, 2.5, "x");
  check("ISO formats", std::string(b) == "7 -1  2.50 x");
  char *q = smprint("%lud %s", 7UL, "x");
  check("print's formats", std::string(q) == "7 x");
  std::free(q);
  uchar r[32] = {};
  int set = 0;
  check("getentropy", getentropy(r, sizeof r) == 0);
  for (uchar c : r)
    set += c != 0;
  check("random bytes", set > 16);
  check("random_device", std::random_device{}() != std::random_device{}());
}

int main() {
  language();
  floating();
  memory();
  libc();
  std::puts(failed ? "failed" : "all ok");
  return failed != 0;
}
