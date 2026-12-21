---
tags:
  - rules/function
  - rules/AbilityRegistry
owner: "[[AbilityRegistry]]"
kind: "public function"
header: "server/src/rules/abilities/Ability.hpp"
---

# `Game::Rules::abilityFor`

> Part of [[AbilityRegistry]] · public function · `server/src/rules/abilities/Ability.hpp` · `server/src/rules/abilities/Registry.cpp`

```cpp
const Ability &abilityFor(const HeroDefinition &definition);
```

The ability of a hero; an [[UnimplementedAbility]] if its id is not registered.

## Returns
A reference to a static object; never dangling.

## See also
- [[AbilityRegistry]]
