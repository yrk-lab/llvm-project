// C++ with libc++, 6c's objects (mixc.c), and the system's libdraw and
// libbio in one program.  Prints ok or FAIL per check; with a display it
// draws and reads the pixels back.
#include <u.h>
#include <libc.h>
#include <bio.h>
#include <draw.h>
#include "mix.h"

#include <algorithm>
#include <format>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

static int failed;

static void check(const char *name, bool ok) {
  std::cout << (ok ? "ok " : "FAIL ") << name << "\n";
  if (!ok)
    failed++;
}

int cxxadd(int a, int b) { return a + b; }

struct Shape {
  virtual ~Shape() = default;
  virtual void paint(Image *dst, Image *color) = 0;
};
struct Box : Shape {
  Rectangle r;
  Box(int a, int b, int c, int d) : r(Rect(a, b, c, d)) {}
  void paint(Image *dst, Image *color) override { draw(dst, r, color, nil, ZP); }
};
struct Line : Shape {
  Point a, b;
  Line(Point p, Point q) : a(p), b(q) {}
  void paint(Image *dst, Image *color) override { line(dst, a, b, 0, 0, 0, color, ZP); }
};

static void drawing() {
  if (initdraw(nil, nil, "mix") < 0) {
    std::cout << "no display\n";
    return;
  }
  Image *im = allocimage(display, Rect(0, 0, 64, 64), RGB24, 0, DWhite);
  Image *red = allocimage(display, Rect(0, 0, 1, 1), RGB24, 1, DRed);
  std::vector<std::unique_ptr<Shape>> shapes;
  shapes.push_back(std::make_unique<Box>(8, 8, 24, 24));
  shapes.push_back(std::make_unique<Line>(Pt(0, 40), Pt(63, 40)));
  for (auto &s : shapes)
    s->paint(im, red);
  std::vector<uchar> pix(64 * 64 * 3);
  int n = unloadimage(im, im->r, pix.data(), pix.size());
  check("unloadimage", n == (int)pix.size());
  int count = 0;
  for (size_t i = 0; i < pix.size(); i += 3)
    if (pix[i] == 0 && pix[i + 2] == 0xff)
      count++;
  check("16*16 + 64 red pixels", count == 16 * 16 + 64);
}

int main(int argc, char **argv) {
  static char names[][8] = {"bolt", "gear", "axle"};
  std::vector<Part> parts;
  for (int i = 0; i < 3; i++)
    parts.push_back(mkpart(i + 1, names[i], 1.5 * i));
  check("struct size", sizeof(Part) == partsize());
  check("struct fields", parts[2].id == 3 && parts[2].on == 3 &&
                             parts[2].kind == 21 && parts[2].in.tag == 'a' &&
                             parts[2].weight == 3.0);
  check("C adds up C++'s vector", total(parts.data(), 3) == 1.5 * 2 + 3.0 * 3);
  std::map<std::string, double> m;
  eachpart(parts.data(), 3, [](Part p, void *v) {
    (*static_cast<std::map<std::string, double> *>(v))[p.name] = p.weight;
  }, &m);
  check("C calls a lambda", m.size() == 3 && m["gear"] == 1.5);
  check("C calls C++", callcxx(20) == 42);

  std::ostringstream os;
  for (auto &[k, v] : m)
    os << k << '=' << v << ' ';
  check("streams", os.str() == "axle=3 bolt=0 gear=1.5 ");
  check("format", std::format("{:>5}|{:.2f}|{:#x}", "ab", 2.5, 255) == "   ab|2.50|0xff");

  Biobuf *b = Bopen(argv[0], OREAD);
  check("Bopen", b != nil && Bgetc(b) >= 0);
  Bterm(b);
  char *s = smprint("%s %d %.1f", "smprint", 7, 0.5);
  check("smprint", std::string(s) == "smprint 7 0.5");
  std::free(s);
  if (argc > 1)
    drawing();
  std::cout << (failed ? "failed\n" : "all ok\n");
  return failed != 0;
}
