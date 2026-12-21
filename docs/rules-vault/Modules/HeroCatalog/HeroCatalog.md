---
tags:
  - rules/module
cpp: "Game::Rules"
header: "server/src/rules/Heroes.hpp"
source: "server/src/rules/Heroes.cpp"
---

# HeroCatalog

> `Game::Rules` · module · `server/src/rules/Heroes.hpp` · `server/src/rules/Heroes.cpp`

**The eight launch heroes (§11) and lookups into them.**

## Functions
| Member | Kind | Summary |
|---|---|---|
| [[HeroCatalog.heroCatalog\|heroCatalog]] | public | All eight [[HeroDefinition]]s in roster ([[HeroId]]) order. |
| [[HeroCatalog.heroDefinition\|heroDefinition]] | public | The definition of one hero. |
| [[HeroCatalog.playableHeroes\|playableHeroes]] | public | Heroes with `playable() == true`, in roster order. |
| [[HeroCatalog.findHero\|findHero]] | public | Looks a hero up by protocol key (e.g. `"achilles"`). |
