---
tags:
  - rules/method
  - rules/Board
owner: "[[Board]]"
kind: "public method"
header: "server/src/rules/Board.hpp"
---

# `Board::at`

> Part of [[Board]] · public method · `server/src/rules/Board.hpp` · `server/src/rules/Board.cpp`

```cpp
Terrain at(Hex h) const;
```

Terrain of a hex on the board.

## Throws
`std::out_of_range` for a hex off the board.

## Notes
Use [[Board.terrainAt]] when the hex may be off the board.

## See also
- [[Board]]
