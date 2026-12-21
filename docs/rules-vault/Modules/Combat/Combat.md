---
tags:
  - rules/namespace
cpp: "Game::Rules::Combat"
header: "server/src/rules/Combat.hpp"
source: "server/src/rules/Combat.cpp"
---

# Combat

> `Game::Rules::Combat` · namespace · `server/src/rules/Combat.hpp` · `server/src/rules/Combat.cpp`

**The damage pipeline of R9 and §13.3.**

Order matters: the push is computed from **raw** damage, so armour never shortens a
push and slam damage never extends one. Full walk-through in [[Damage pipeline]].

## Functions
| Member | Kind | Summary |
|---|---|---|
| [[Combat.resolve\|resolve]] | public | Computes the full result of one hit without changing anything. |
| [[Combat.previewSlice\|previewSlice]] | public | What a slice would do if the hero stepped onto `landing` (must be adjacent to the enemy). Includes Momentum. |
| [[Combat.apply\|apply]] | public | Resolves a hit and applies it: moves the target, subtracts the wound, ends the round on a knockout. |
| [[Combat.drop\|drop]] | public | A hero on a ring as it falls into the sea (§8): chasm damage through the defences, no source and no push, then lands on the nearest free hex. |

## Internal
| Member | Kind | Summary |
|---|---|---|
| [[Combat.applyDefences\|applyDefences]] | internal (anonymous namespace) | Steps 5–7: reductions with floors, multiplier, immunity. |
