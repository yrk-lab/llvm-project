// Static constructors run by priority, then in the order of the files on
// the link line; destructors in reverse.  With init2.cc; prints:
//	+200 +1 +2 main 3 -3 -2 -1 -200
// and exits with status 7.
#include <u.h>
#include <libc.h>
#include "init.h"

Trace first(1);
__attribute__((init_priority(200))) Trace early(200);
extern double inf;
double inf = 1 / (first.n - 1.0);

int main() {
  static Trace local(3);
  print("main %d ", inf > 1e300 ? local.n : 0);
  return 7;
}
