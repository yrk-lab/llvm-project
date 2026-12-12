// fstream and std::filesystem over APE.  Prints "ok name" per check
// and "FAIL name" otherwise; exits 1 if anything failed.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <sys/stat.h>

namespace fs = std::filesystem;
static int failed;

static void check(const char *name, bool ok) {
  std::printf("%s %s\n", ok ? "ok" : "FAIL", name);
  if (!ok)
    failed++;
}

int main() {
  std::error_code ec;
  fs::path d = "/tmp/fstest";
  fs::remove_all(d, ec);
  check("create_directories", fs::create_directories(d / "a" / "b", ec) && !ec);
  {
    std::ofstream o(d / "a" / "f.txt");
    o << "hello " << 42 << "\n";
  }
  std::ifstream i(d / "a" / "f.txt");
  std::string w;
  int n = 0;
  i >> w >> n;
  check("fstream", w == "hello" && n == 42);
  check("exists", fs::exists(d / "a" / "f.txt"));
  check("file_size", fs::file_size(d / "a" / "f.txt", ec) == 9 && !ec);
  check("is_directory", fs::is_directory(d / "a" / "b"));
  int count = 0;
  for (auto &e : fs::directory_iterator(d / "a", ec)) {
    (void)e;
    count++;
  }
  check("directory_iterator", count == 2 && !ec);
  fs::rename(d / "a" / "f.txt", d / "g.txt", ec);
  check("rename", !ec && fs::exists(d / "g.txt"));
  auto t = fs::last_write_time(d / "g.txt", ec);
  check("last_write_time", !ec && t.time_since_epoch().count() != 0);
  struct stat st;
  check("st_mtim", stat("/tmp/fstest/g.txt", &st) == 0 && st.st_mtim.tv_nsec == 0 &&
                       st.st_mtime > 1000000000);
  fs::resize_file(d / "g.txt", 3, ec);
  check("resize_file", !ec && fs::file_size(d / "g.txt") == 3);
  check("absolute", fs::absolute("x", ec).is_absolute());
  check("remove_all", fs::remove_all(d, ec) == 4 && !ec && !fs::exists(d));
  if (failed) {
    std::printf("%d failed\n", failed);
    return 1;
  }
  std::printf("all ok\n");
  return 0;
}
