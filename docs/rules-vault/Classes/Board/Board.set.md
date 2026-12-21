---
tags:
  - rules/method
  - rules/Board
owner: "[[Board]]"
kind: "public method"
header: "server/src/rules/Board.hpp"
---

# `Board::set`

> Part of [[Board]] · public method · `server/src/rules/Board.hpp` · `server/src/rules/Board.cpp`

```cpp
void set(Hex h, Terrain t);
```

Changes the terrain of a hex (map generation, tests, collapse).

## Throws
`std::out_of_range` for a hex off the board.

## See also
- [[Board]]
