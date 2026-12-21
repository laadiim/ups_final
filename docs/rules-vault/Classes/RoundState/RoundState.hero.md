---
tags:
  - rules/method
  - rules/RoundState
owner: "[[RoundState]]"
kind: "public method"
header: "server/src/rules/RoundState.hpp"
---

# `RoundState::hero`

> Part of [[RoundState]] · public method · `server/src/rules/RoundState.hpp` · `server/src/rules/RoundState.cpp`

```cpp
const HeroState &hero(int seat) const;
HeroState &hero(int seat);
```

Hero of a seat. The seat is masked with `& 1`, so any int is safe.

## See also
- [[RoundState]]
