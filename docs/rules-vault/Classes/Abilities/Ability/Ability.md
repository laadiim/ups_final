---
tags:
  - rules/class
cpp: "Game::Rules::Ability"
header: "server/src/rules/abilities/Ability.hpp"
source: "server/src/rules/abilities/Registry.cpp"
---

# Ability

> `Game::Rules::Ability` · class · `server/src/rules/abilities/Ability.hpp` · `server/src/rules/abilities/Registry.cpp`

**Abstract base of a hero's active. Limited by the cooldown alone; never costs move points (§7.2).**

One stateless `const` instance per ability lives in Registry.cpp; look it up with
[[AbilityRegistry.abilityFor]]. All state is in [[HeroState]] / [[RoundState]].

| Subclass | Hero | Ability id |
|---|---|---|
| [[MyrmidonCharge]] | Achilles | `myrmidon_charge` |
| [[HerculeanThrow]] | Heracles | `herculean_throw` |
| [[GorgonsGaze]] | Perseus | `gorgons_gaze` |
| [[BowOfIthaca]] | Odysseus | `bow_of_ithaca` |
| [[UnimplementedAbility]] | everyone else | `unimplemented` |

**Adding an ability:** subclass in `abilities/Abilities.hpp`, implement in its own
`.cpp` (add it to `server/CMakeLists.txt`), register it in `find()` in Registry.cpp,
set `abilityLive = true` in Heroes.cpp.

## Methods
| Member | Kind | Summary |
|---|---|---|
| [[Ability.id\|id]] | pure virtual | Same as [[HeroDefinition]]`::abilityId`; the protocol `ability_id`. |
| [[Ability.canUse\|canUse]] | pure virtual | Off cooldown and anything else the ability needs (e.g. adjacency for the throw). |
| [[Ability.targets\|targets]] | pure virtual | Hexes the player may pick. The client highlights exactly these (OPTIONS `ABILITY`). |
| [[Ability.execute\|execute]] | pure virtual | Carries the ability out. Only called with a target from `targets()`. |
