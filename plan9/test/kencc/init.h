struct Trace {
  int n;
  Trace(int i) : n(i) {
    if (n != 3)
      print("+%d ", n);
  }
  ~Trace() { print("-%d%s", n, n == 200 ? "\n" : " "); }
};
