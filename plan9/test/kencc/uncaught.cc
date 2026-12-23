// Ends by std::terminate: nothing catches the exception, a noexcept
// function throws it, or a thread does.
#include <cstring>
#include <stdexcept>
#include <thread>

static void thrower() { throw std::runtime_error("nobody"); }
static void promise() noexcept { thrower(); }

int main(int argc, char **argv) {
  if (argc > 1 && !std::strcmp(argv[1], "noexcept")) {
    try {
      promise();
    } catch (...) {
    }
  } else if (argc > 1) {
    std::thread(thrower).join();
  } else
    thrower();
  return 0;
}
