---
tags:
  - rules/method
  - rules/Ability
owner: "[[Ability]]"
kind: "pure virtual"
header: "server/src/rules/abilities/Ability.hpp"
---

# `Ability::id`

> Part of [[Ability]] · pure virtual · `server/src/rules/abilities/Ability.hpp` · `server/src/rules/abilities/Registry.cpp`

```cpp
virtual std::string_view id() const = 0;
```

Same as [[HeroDefinition]]`::abilityId`; the protocol `ability_id`.

## See also
- [[Ability]]
