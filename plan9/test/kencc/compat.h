// in both compat.cc and compat2.cc: each must be there once in the program
template <class T> inline T &shared() {
  static T v;
  return v;
}
struct Base {
  virtual ~Base() {}
};
struct Derived : Base {
  int n = 5;
};
int *other_shared();
int other_value();
bool other_is_derived(Base *);
inline Base *make_derived() { return new Derived; }
