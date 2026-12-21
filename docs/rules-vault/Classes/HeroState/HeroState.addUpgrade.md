---
tags:
  - rules/method
  - rules/HeroState
owner: "[[HeroState]]"
kind: "public method"
header: "server/src/rules/HeroState.hpp"
---

# `HeroState::addUpgrade`

> Part of [[HeroState]] · public method · `server/src/rules/HeroState.hpp` · `server/src/rules/HeroState.cpp`

```cpp
void addUpgrade(UpgradeId id);
```

Adds an upgrade and recomputes the derived stats.

## Side effects
Vigor and Titan's Vigor also heal by exactly the max-health they added. Health is clamped to the new maximum.

## Notes
Called by [[MatchState.take]]. Never call it directly from the app; go through [[Match.apply]] with a [[Take]] action.

## See also
- [[HeroState]]
