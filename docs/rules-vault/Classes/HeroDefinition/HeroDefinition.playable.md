---
tags:
  - rules/method
  - rules/HeroDefinition
owner: "[[HeroDefinition]]"
kind: "public method"
header: "server/src/rules/Heroes.hpp"
---

# `HeroDefinition::playable`

> Part of [[HeroDefinition]] · public method · `server/src/rules/Heroes.hpp` · `server/src/rules/Heroes.cpp`

```cpp
constexpr bool playable() const;
```

`passiveLive && abilityLive`: offered at hero select only when both halves of the kit work.

## See also
- [[HeroDefinition]]
- [[HeroCatalog.playableHeroes]]
