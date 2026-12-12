// libc++'s wide characters and random_device over APE.  Prints "ok
// name" per check and "FAIL name" otherwise; exits with status "fail"
// if anything failed.
#include <cstdio>
#include <cstdlib>
#include <cwctype>
#include <locale>
#include <random>
#include <sstream>
#include <string>

static int failed;

static void check(const char *name, bool ok) {
  std::printf("%s %s\n", ok ? "ok" : "FAIL", name);
  if (!ok)
    failed++;
}

int main() {
  std::wstring w = L"héllo";
  w += L" €";
  check("wstring", w.size() == 7 && w[1] == 0xE9 && w.back() == 0x20AC);
  check("to_wstring", std::to_wstring(-42) == L"-42");
  check("stoi wide", std::stoi(std::wstring(L"123")) == 123);

  std::wostringstream os;
  os << L"x=" << 3.5 << L' ' << 17;
  check("wostringstream", os.str() == L"x=3.5 17");

  std::wistringstream is(L"12 abc");
  int n = 0;
  std::wstring word;
  is >> n >> word;
  check("wistringstream", n == 12 && word == L"abc");

  const std::ctype<wchar_t> &ct = std::use_facet<std::ctype<wchar_t>>(std::locale());
  check("ctype<wchar_t>", ct.toupper(L'q') == L'Q' && ct.is(std::ctype_base::digit, L'5'));
  check("widen", ct.widen('z') == L'z');

  std::random_device rd;
  unsigned a = rd(), b = rd(), c = rd();
  check("random_device", !(a == b && b == c));

  std::mt19937 gen(rd());
  std::uniform_int_distribution<int> d(1, 6);
  int r = d(gen);
  check("distribution", r >= 1 && r <= 6);

  if (failed) {
    std::printf("%d failed\n", failed);
    std::exit(1);
  }
  std::printf("all ok\n");
  return 0;
}
