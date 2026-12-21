---
tags:
  - rules/method
  - rules/Board
owner: "[[Board]]"
kind: "public method"
header: "server/src/rules/Board.hpp"
---

# `Board::hexes`

> Part of [[Board]] · public method · `server/src/rules/Board.hpp` · `server/src/rules/Board.cpp`

```cpp
const std::vector<Hex> &hexes() const;
```

Every hex of the board, in the order of the protocol terrain string (q ascending, then r).

## Notes
Iterate this together with [[Board.at]] to build the terrain string — see [[Building SNAPSHOT]].

## See also
- [[Board]]
