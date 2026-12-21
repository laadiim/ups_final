---
tags:
  - rules/method
  - rules/Board
owner: "[[Board]]"
kind: "public method"
header: "server/src/rules/Board.hpp"
---

# `Board::stopsPush`

> Part of [[Board]] · public method · `server/src/rules/Board.hpp` · `server/src/rules/Board.cpp`

```cpp
bool stopsPush(Hex h) const;
```

A push travelling into this hex stops (R6): boulders, the Omphalos, and the edge of the board.

## Notes
Unlike the others, off the board is **not** treated as chasm here: a push off the edge stops and slams. Chasms do not stop a push, the victim falls in (R8). The other hero also stops a push, but that is checked in [[Combat.resolve]], not here.

## See also
- [[Board]]
