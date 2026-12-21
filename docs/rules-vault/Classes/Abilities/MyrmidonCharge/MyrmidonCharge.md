---
tags:
  - rules/class
cpp: "Game::Rules::MyrmidonCharge"
header: "server/src/rules/abilities/Abilities.hpp"
source: "server/src/rules/abilities/MyrmidonCharge.cpp"
---

# MyrmidonCharge

> `Game::Rules::MyrmidonCharge` · class · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/MyrmidonCharge.cpp`

**Achilles, cooldown 3: dash up to 4 hexes in a straight line, free of MP; the first enemy in the path takes 2 and is pushed 2.**

Inherits [[Ability]]. The **target is the landing hex**. A hex short of the enemy is a dash that does not strike; the hex right before them is the charge. When he is already adjacent, the landing hex is the one he stands on.

## Methods
| Member | Kind | Summary |
|---|---|---|
| [[MyrmidonCharge.id\|id]] | override | Returns `myrmidon_charge` (`kId`). |
| [[MyrmidonCharge.canUse\|canUse]] | override | [[HeroState.abilityReady]]. |
| [[MyrmidonCharge.targets\|targets]] | override | For each of the six directions, every passable hex up to `abilityRange`; when the enemy is met the hex before them (possibly his own) is the charge target. |
| [[MyrmidonCharge.execute\|execute]] | override | Dashes to `target`, then strikes if the enemy is directly beyond in the dash direction. |
