---
tags:
  - rules/method
  - rules/HeroState
owner: "[[HeroState]]"
kind: "public method"
header: "server/src/rules/HeroState.hpp"
---

# `HeroState::upgrades`

> Part of [[HeroState]] · public method · `server/src/rules/HeroState.hpp` · `server/src/rules/HeroState.cpp`

```cpp
const std::vector<UpgradeId> &upgrades() const;
```

Upgrades held, in the order taken. A stacking upgrade appears once per copy (as SNAPSHOT expects).

## See also
- [[HeroState]]
