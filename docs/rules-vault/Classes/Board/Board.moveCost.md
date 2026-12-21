---
tags:
  - rules/method
  - rules/Board
owner: "[[Board]]"
kind: "public method"
header: "server/src/rules/Board.hpp"
---

# `Board::moveCost`

> Part of [[Board]] · public method · `server/src/rules/Board.hpp` · `server/src/rules/Board.cpp`

```cpp
int moveCost(Hex h) const;
```

Move points to step onto the hex for a hero with no modifiers; [[kImpassableCost]] if impassable.

## See also
- [[Board]]
- [[Movement.stepCost]]
