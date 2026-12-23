// More static objects than libc's atexit has room for, destroyed even
// though the program ends with exits, and stdio's buffer written out.
// Prints "100 made, 100 destroyed".
#include <u.h>
#include <libc.h>
#include <cstdio>
#include <utility>

static int made, gone;
struct Obj {
  Obj() { made++; }
  ~Obj() {
    if (++gone == 100)
      print("%d destroyed\n", gone);
  }
};
template <int N> Obj &obj() {
  static Obj o;
  return o;
}
template <int... N> static void all(std::integer_sequence<int, N...>) {
  (obj<N>(), ...);
}

int main() {
  all(std::make_integer_sequence<int, 100>{});
  std::printf("%d made, ", made);
  std::fflush(stdout);
  exits(nil);
}
