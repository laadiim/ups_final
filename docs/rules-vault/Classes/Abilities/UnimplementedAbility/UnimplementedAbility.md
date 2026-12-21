---
tags:
  - rules/class
cpp: "Game::Rules::UnimplementedAbility"
header: "server/src/rules/abilities/Abilities.hpp"
source: "server/src/rules/abilities/Registry.cpp"
---

# UnimplementedAbility

> `Game::Rules::UnimplementedAbility` · class · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/Registry.cpp`

**Stand-in for a catalogued ability with no implementation. Never usable, so the rules never execute it.**

Inherits [[Ability]]. Returned by [[AbilityRegistry.abilityFor]] for Atalanta, Ajax, Theseus and Orpheus. Those heroes are not playable, so in a real match it is never reached.

## Methods
| Member | Kind | Summary |
|---|---|---|
| [[UnimplementedAbility.id\|id]] | override | Returns `unimplemented` (`kId`). |
| [[UnimplementedAbility.canUse\|canUse]] | override | Always `false`. |
| [[UnimplementedAbility.targets\|targets]] | override | Always empty. |
| [[UnimplementedAbility.execute\|execute]] | override | Throws `std::logic_error`. |
