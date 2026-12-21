---
tags:
  - rules/method
  - rules/HeroState
owner: "[[HeroState]]"
kind: "constructor"
header: "server/src/rules/HeroState.hpp"
---

# `HeroState::HeroState`

> Part of [[HeroState]] · constructor · `server/src/rules/HeroState.hpp` · `server/src/rules/HeroState.cpp`

```cpp
HeroState(int index, const HeroDefinition &definition, Hex position, const RulesConfig &rules = RulesConfig{});
```

Creates a hero at full health with no upgrades.

## Parameters
| Name | Meaning |
|---|---|
| `index` | seat, 0 or 1 |
| `definition` | must outlive the hero — use the catalog ([[HeroCatalog.heroDefinition]]) |
| `position` | start hex |
| `rules` | copied |

## See also
- [[HeroState]]
