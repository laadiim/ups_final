---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "public method"
header: "server/src/rules/Match.hpp"
---

# `Match::pickedHero`

> Part of [[Match]] · public method · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
std::optional<HeroId> pickedHero(int seat) const;
```

The hero a seat picked, if any (`seat & 1`).

## See also
- [[Match]]
