---
tags:
  - rules/method
  - rules/Random
owner: "[[Random]]"
kind: "private"
header: "server/src/rules/Random.hpp"
---

# `Random::bounded`

> Part of [[Random]] · private · `server/src/rules/Random.hpp` · `server/src/rules/Random.cpp`

```cpp
std::uint64_t bounded(std::uint64_t n);
```

Uniform value in `[0, n)` for `n > 0`, by rejection sampling (no modulo bias).

## See also
- [[Random]]
