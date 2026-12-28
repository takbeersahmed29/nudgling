// Minimal test runner: no dependencies, one process. SPDX-License-Identifier: MIT
#pragma once
#include <math.h>
#include <stdio.h>
#include <string.h>

#include <vector>

struct TestCase {
  const char* name;
  void (*fn)();
};
inline std::vector<TestCase>& tests() {
  static std::vector<TestCase> t;
  return t;
}
inline int& failures() {
  static int f = 0;
  return f;
}
inline int& checks() {
  static int c = 0;
  return c;
}
struct Register {
  Register(const char* n, void (*f)()) { tests().push_back({n, f}); }
};

#define CAT2(a, b) a##b
#define CAT(a, b) CAT2(a, b)
#define TEST(name)                                                 \
  static void CAT(test_, __LINE__)();                              \
  static Register CAT(reg_, __LINE__)(name, CAT(test_, __LINE__)); \
  static void CAT(test_, __LINE__)()

#define CHECK(cond)                                                \
  do {                                                             \
    ++checks();                                                    \
    if (!(cond)) {                                                 \
      ++failures();                                                \
      printf("    FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
    }                                                              \
  } while (0)
#define CHECK_NEAR(a, b, tol) CHECK(fabs(double(a) - double(b)) <= double(tol))
#define CHECK_STR(a, b) CHECK(strcmp((a), (b)) == 0)
