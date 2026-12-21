#pragma once

// Shared by all test files: a failed check is printed and makes the test
// program exit non-zero.

#include <cstdio>
#include <string>

namespace test {

inline int &failures() {
  static int count = 0;
  return count;
}

inline void check(bool ok, const std::string &what) {
  if (!ok) {
    std::fprintf(stderr, "SELHALO: %s\n", what.c_str());
    ++failures();
  }
}

} // namespace test
