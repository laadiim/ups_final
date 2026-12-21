---
tags:
  - rules/function
  - rules/LineOfSight
owner: "[[LineOfSight]]"
kind: "public function"
header: "server/src/rules/LineOfSight.hpp"
---

# `LineOfSight::rayCast`

> Part of [[LineOfSight]] · public function · `server/src/rules/LineOfSight.hpp` · `server/src/rules/LineOfSight.cpp`

```cpp
std::vector<Hex> rayCast(const Board &board, Hex origin, Hex direction, int range);
```

Hexes a straight shot passes through, starting one out from `origin`, stopping at the first sight-blocker (included) or the board edge.

## Notes
Not used by the current abilities.

## See also
- [[LineOfSight]]
