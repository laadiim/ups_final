---
tags:
  - rules/method
  - rules/Board
owner: "[[Board]]"
kind: "public method"
header: "server/src/rules/Board.hpp"
---

# `Board::blockingNeighbours`

> Part of [[Board]] · public method · `server/src/rules/Board.hpp` · `server/src/rules/Board.cpp`

```cpp
int blockingNeighbours(Hex h) const;
```

How many of the six neighbours stop a push — the GDD's "exits" count (§9.4).

## Notes
Not used by the rules yet; intended for Theseus' Minotaur Slayer.

## See also
- [[Board]]
