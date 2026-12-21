---
tags:
  - rules/class
cpp: "Game::Rules::HerculeanThrow"
header: "server/src/rules/abilities/Abilities.hpp"
source: "server/src/rules/abilities/HerculeanThrow.cpp"
---

# HerculeanThrow

> `Game::Rules::HerculeanThrow` · class · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/HerculeanThrow.cpp`

**Heracles, cooldown 4: grab an adjacent enemy, deal 1 and hurl them up to 3 hexes in any direction. Slam and chasm rules apply.**

Inherits [[Ability]]. The **target is where the enemy lands**, on one of the six lines out of their hex. A landing hex with a stopper right behind it throws at full strength (a slam is never worse for Heracles), and a stopper on the board (boulder, Omphalos, Heracles himself) may be picked directly, which is how an enemy already against a wall is thrown into it.

## Methods
| Member | Kind | Summary |
|---|---|---|
| [[HerculeanThrow.id\|id]] | override | Returns `herculean_throw` (`kId`). |
| [[HerculeanThrow.canUse\|canUse]] | override | [[HeroState.abilityReady]] **and** adjacent to the enemy. |
| [[HerculeanThrow.targets\|targets]] | override | Along each direction from the enemy, up to `reach = min(max(0, abilityPush - pushResistance), maxPush)` hexes; includes a stopper on the board, stops after a chasm. |
| [[HerculeanThrow.execute\|execute]] | override | Throws the enemy toward `target`. |
