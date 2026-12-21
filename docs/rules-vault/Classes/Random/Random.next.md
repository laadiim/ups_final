---
tags:
  - rules/method
  - rules/Random
owner: "[[Random]]"
kind: "public method"
header: "server/src/rules/Random.hpp"
---

# `Random::next`

> Part of [[Random]] · public method · `server/src/rules/Random.hpp` · `server/src/rules/Random.cpp`

```cpp
int next(int maxExclusive);
int next(int minInclusive, int maxExclusive);
```

Uniform integer in `[0, max)` or `[min, max)`, without modulo bias.

## Returns
0 if `maxExclusive <= 0`; `minInclusive` if the range is empty. Never throws.

## Notes
The two-argument form widens to 64 bits first, so ranges wider than INT_MAX are fine.

## See also
- [[Random]]
