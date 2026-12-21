---
tags:
  - rules/namespace
cpp: "Game::Rules::LineOfSight"
header: "server/src/rules/LineOfSight.hpp"
source: "server/src/rules/LineOfSight.cpp"
---

# LineOfSight

> `Game::Rules::LineOfSight` · namespace · `server/src/rules/LineOfSight.hpp` · `server/src/rules/LineOfSight.cpp`

**R11: straight-line sight between hex centres, blocked by boulders and the Omphalos.**

## Functions
| Member | Kind | Summary |
|---|---|---|
| [[LineOfSight.isClear\|isClear]] | public | Sight is clear unless the segment passes through a blocker. Along an exact border it is blocked only when **both** bordering hexes block. |
| [[LineOfSight.rayCast\|rayCast]] | public | Hexes a straight shot passes through, starting one out from `origin`, stopping at the first sight-blocker (included) or the board edge. |

## Internal
| Member | Kind | Summary |
|---|---|---|
| [[LineOfSight.isTraceBlocked\|isTraceBlocked]] | internal (anonymous namespace) | One trace: any interior hex blocks sight. |
