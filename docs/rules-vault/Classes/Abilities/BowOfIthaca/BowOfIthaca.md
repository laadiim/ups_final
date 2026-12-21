---
tags:
  - rules/class
cpp: "Game::Rules::BowOfIthaca"
header: "server/src/rules/abilities/Abilities.hpp"
source: "server/src/rules/abilities/BowOfIthaca.cpp"
---

# BowOfIthaca

> `Game::Rules::BowOfIthaca` · class · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/BowOfIthaca.cpp`

**Odysseus, cooldown 3: fire up to 4 hexes; the enemy takes 2 and is pushed 2 (R4). Requires line of sight.**

Inherits [[Ability]]. Line of sight is the binding constraint: any enemy within range with a clear segment may be struck, and the push travels along that segment. The Great Bow: 3 damage, push 3, range 6.

## Methods
| Member | Kind | Summary |
|---|---|---|
| [[BowOfIthaca.id\|id]] | override | Returns `bow_of_ithaca` (`kId`). |
| [[BowOfIthaca.canUse\|canUse]] | override | [[HeroState.abilityReady]]. |
| [[BowOfIthaca.targets\|targets]] | override | `{enemy position}` if within `abilityRange` and [[LineOfSight.isClear]], else empty. |
| [[BowOfIthaca.execute\|execute]] | override | [[Combat.apply]] with `abilityDamage`, direction [[HexMath.pushDirection]] from Odysseus to the target, `extraPush = abilityPush - abilityDamage`. |
