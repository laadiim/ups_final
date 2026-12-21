---
tags:
  - rules/module
cpp: "Game::Rules"
header: "server/src/rules/abilities/Ability.hpp"
source: "server/src/rules/abilities/Registry.cpp"
---

# AbilityRegistry

> `Game::Rules` · module · `server/src/rules/abilities/Ability.hpp` · `server/src/rules/abilities/Registry.cpp`

**Free functions mapping a hero to its ability object.**

## Functions
| Member | Kind | Summary |
|---|---|---|
| [[AbilityRegistry.abilityFor\|abilityFor]] | public | The ability of a hero; an [[UnimplementedAbility]] if its id is not registered. |
| [[AbilityRegistry.isImplemented\|isImplemented]] | public | The hero's ability id is registered. |

## Internal
| Member | Kind | Summary |
|---|---|---|
| [[AbilityRegistry.find\|find]] | internal (anonymous namespace) | Linear lookup over the four registered abilities. |
