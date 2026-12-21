---
tags:
  - rules/method
  - rules/HeroState
owner: "[[HeroState]]"
kind: "private"
header: "server/src/rules/HeroState.hpp"
---

# `HeroState::recomputeDerived`

> Part of [[HeroState]] · private · `server/src/rules/HeroState.hpp` · `server/src/rules/HeroState.cpp`

```cpp
void recomputeDerived();
```

Signature upgrades override the ability numbers first (Great Bow 3/3/6, Averted Eye
1/0/4, Twelve Labours 2/5/def), then the general modifiers (Wrath, Hunter's Eye,
Focus) are added. See the table in [[UpgradeId]].

## See also
- [[HeroState]]
