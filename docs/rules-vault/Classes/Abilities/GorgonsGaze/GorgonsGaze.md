---
tags:
  - rules/class
cpp: "Game::Rules::GorgonsGaze"
header: "server/src/rules/abilities/Abilities.hpp"
source: "server/src/rules/abilities/GorgonsGaze.cpp"
---

# GorgonsGaze

> `Game::Rules::GorgonsGaze` · class · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/GorgonsGaze.cpp`

**Perseus, cooldown 4: an enemy within 3 in line of sight has zero MP on their next turn. No damage, no push (unless upgraded).**

Inherits [[Ability]]. The Averted Eye reaches 4 and deals 1, still without a push. Wrath adds damage too.

## Methods
| Member | Kind | Summary |
|---|---|---|
| [[GorgonsGaze.id\|id]] | override | Returns `gorgons_gaze` (`kId`). |
| [[GorgonsGaze.canUse\|canUse]] | override | [[HeroState.abilityReady]]. |
| [[GorgonsGaze.targets\|targets]] | override | `{enemy position}` if within `abilityRange` and [[LineOfSight.isClear]], else empty. |
| [[GorgonsGaze.execute\|execute]] | override | Sets the enemy's `affectedByGorgonsGaze`; deals damage only if `abilityDamage() > 0`. |
