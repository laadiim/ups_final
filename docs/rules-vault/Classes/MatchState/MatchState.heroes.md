---
tags:
  - rules/method
  - rules/MatchState
owner: "[[MatchState]]"
kind: "public method"
header: "server/src/rules/MatchState.hpp"
---

# `MatchState::heroes`

> Part of [[MatchState]] · public method · `server/src/rules/MatchState.hpp` · `server/src/rules/MatchState.cpp`

```cpp
std::array<HeroState, 2> &heroes();
const std::array<HeroState, 2> &heroes() const;
```

Both heroes, kept across rounds.

## See also
- [[MatchState]]
