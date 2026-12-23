// C++ in a program of the system's libthread: its main, threads, procs and
// channels.  Prints ok or FAIL per check.
#include <u.h>
#include <libc.h>
#include <thread.h>

#include <cerrno>
#include <cstdlib>
#include <mutex>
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

void threadmain(int argc, char **argv) {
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
  if (failed)
    threadexitsall("failed");
  threadexitsall(nil);
}
