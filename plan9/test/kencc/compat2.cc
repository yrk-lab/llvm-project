#include "compat.h"

int *other_shared() { return &shared<int>(); }
int other_value() { return shared<int>(); }
bool other_is_derived(Base *b) {
  Derived *d = dynamic_cast<Derived *>(b);
  bool ok = d != nullptr && d->n == 5;
  delete b;
  return ok;
}
