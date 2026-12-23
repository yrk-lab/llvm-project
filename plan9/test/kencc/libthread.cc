// C++ in a program of the system's libthread: its main, threads, procs and
// channels, and std::thread beside them.  Prints ok or FAIL per check.  With
// exit it calls that while threads run, with throw a thread's exception
// isn't caught; both must end all of its processes.
#include <u.h>
#include <libc.h>
#include <thread.h>

#include <atomic>
#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

static int constructed;
static struct Global {
  Global() { constructed = 1; }
  ~Global() { print("destroyed\n"); }
} global;

static int failed;

static void check(const char *name, bool ok) {
  print("%s %s\n", ok ? "ok" : "FAIL", name);
  if (!ok)
    failed++;
}

struct Job {
  Channel *c;
  int n;
};

static std::mutex mu;
static int sum;

static void work(void *v) {
  Job *j = static_cast<Job *>(v);
  std::vector<std::string> words;
  for (int i = 0; i < 1000; i++)
    words.push_back(std::to_string(j->n) + "-" + std::to_string(i));
  {
    std::lock_guard<std::mutex> g(mu);
    sum += words.size();
  }
  sendp(j->c, new std::string(words.back()));
}

// Threads of one process that switch in the middle of try and catch.
static int caught;
static void juggle(void *v) {
  Job *j = static_cast<Job *>(v);
  for (int i = 0; i < 50; i++)
    try {
      yield();
      try {
        std::string s = std::to_string(j->n);
        yield();
        throw s;
      } catch (std::string &s) {
        yield();
        if (s == std::to_string(j->n))
          throw j->n;
      }
    } catch (int n) {
      yield();
      if (n == j->n)
        caught++;
    }
  sendp(j->c, nil);
}

// std::thread: each has its own thread_local, errno and exceptions
static thread_local int own = 7;
static std::atomic<int> gone;
struct Gone {
  int n = 0;
  ~Gone() { gone += n; }
};
static thread_local Gone atend;

static void sleeper() {
  for (;;)
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

static void stdthreads() {
  int good = 0;
  own = 8;
  errno = 5;
  for (int round = 0; round < 20; round++) {
    std::vector<std::thread> v;
    for (int i = 0; i < 8; i++)
      v.emplace_back([&, i] {
        bool fresh = own == 7 && errno == 0;
        own = errno = 100 + i;
        atend.n = 1;
        try {
          std::this_thread::sleep_for(std::chrono::milliseconds(1));
          throw i;
        } catch (int n) {
          std::lock_guard<std::mutex> g(mu);
          good += fresh && n == i && own == 100 + i && errno == 100 + i;
        }
      });
    for (auto &t : v)
      t.join();
  }
  check("std::thread", good == 160 && own == 8 && errno == 5);
  check("destructors of thread_local objects", gone == 160);

  std::condition_variable cv;
  int turn = 0;
  std::thread other([&] {
    std::unique_lock<std::mutex> g(mu);
    for (int i = 1; i < 100; i += 2) {
      cv.wait(g, [&] { return turn == i; });
      turn++;
      cv.notify_all();
    }
  });
  {
    std::unique_lock<std::mutex> g(mu);
    for (int i = 0; i < 100; i += 2) {
      cv.wait(g, [&] { return turn == i; });
      turn++;
      cv.notify_all();
    }
  }
  other.join();
  check("condition_variable", turn == 100);

  // a proc that a std::thread starts is no part of it
  Channel *c = chancreate(sizeof(void *), 0);
  std::thread([c] {
    own = 9;
    proccreate(
        [](void *v) {
          bool apart = own != 9;
          sendp(static_cast<Channel *>(v), apart ? v : nil);
          threadexits(nil);
        },
        c, 64 * 1024);
  }).join();
  check("proccreate in a std::thread", recvp(c) == c);
}

void threadmain(int argc, char **argv) {
  if (argc == 2 && std::strcmp(argv[1], "arg") != 0) {
    std::thread(sleeper).detach();
    proccreate([](void *) { sleeper(); }, nil, 64 * 1024);
    if (!std::strcmp(argv[1], "exit"))
      std::exit(3);
    std::thread([] { throw std::runtime_error("nobody"); }).join();
  }
  check("static constructors", constructed == 1);
  check("argv", argc == 2 && std::string(argv[1]) == "arg");
  Channel *c = chancreate(sizeof(void *), 0);
  Job jobs[6];
  for (int i = 0; i < 6; i++) {
    jobs[i] = {c, i};
    if (i % 2)
      proccreate(work, &jobs[i], 64 * 1024);
    else
      threadcreate(work, &jobs[i], 64 * 1024);
  }
  size_t len = 0;
  for (int i = 0; i < 6; i++) {
    std::string *s = static_cast<std::string *>(recvp(c));
    len += s->size();
    delete s;
  }
  check("threads and procs", len == 6 * 5 && sum == 6000);
  for (int i = 0; i < 6; i++)
    threadcreate(juggle, &jobs[i], 64 * 1024);
  for (int i = 0; i < 6; i++)
    recvp(c);
  check("exceptions in switching threads", caught == 300);
  caught = 0;
  for (int i = 0; i < 6; i++)
    proccreate(juggle, &jobs[i], 64 * 1024);
  for (int i = 0; i < 6; i++)
    recvp(c);
  check("exceptions in procs", caught > 0);
  errno = 0;
  std::strtol("99999999999", nullptr, 10);
  check("errno", errno == ERANGE);
  stdthreads();
  if (failed)
    threadexitsall("failed");
  threadexitsall(nil);
}
