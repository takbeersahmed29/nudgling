// SPDX-License-Identifier: MIT
#include "check.h"

int main(int argc, char** argv) {
  int failedTests = 0, ran = 0;
  for (const TestCase& t : tests()) {
    if (argc > 1 && !strstr(t.name, argv[1])) continue;
    const int before = failures();
    t.fn();
    ++ran;
    const bool ok = failures() == before;
    if (!ok) ++failedTests;
    printf("%s %s\n", ok ? "[ ok ]" : "[FAIL]", t.name);
  }
  printf("\n%d tests, %d checks, %d failed\n", ran, checks(), failedTests);
  return failedTests || !ran ? 1 : 0;
}
