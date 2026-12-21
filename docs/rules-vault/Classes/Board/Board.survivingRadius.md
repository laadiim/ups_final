---
tags:
  - rules/method
  - rules/Board
owner: "[[Board]]"
kind: "public method"
header: "server/src/rules/Board.hpp"
---

# `Board::survivingRadius`

> Part of [[Board]] · public method · `server/src/rules/Board.hpp` · `server/src/rules/Board.cpp`

```cpp
int survivingRadius() const;
```

Starts at `radius()`, decreases by one per [[Board.collapseOutermostRing]], never below 1. Sent in SNAPSHOT as `zbývající_radius`.

## See also
- [[Board]]
