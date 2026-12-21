---
tags:
  - rules/function
  - rules/LineOfSight
owner: "[[LineOfSight]]"
kind: "public function"
header: "server/src/rules/LineOfSight.hpp"
---

# `LineOfSight::isClear`

> Part of [[LineOfSight]] · public function · `server/src/rules/LineOfSight.hpp` · `server/src/rules/LineOfSight.cpp`

```cpp
bool isClear(const Board &board, Hex from, Hex to);
```

Sight is clear unless the segment passes through a blocker. Along an exact border it is blocked only when **both** bordering hexes block.

## Notes
Traces the line with both [[Nudge]] values; end points never block. Used by Bow of Ithaca and Gorgon's Gaze.

## See also
- [[LineOfSight]]
