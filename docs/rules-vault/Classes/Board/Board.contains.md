---
tags:
  - rules/method
  - rules/Board
owner: "[[Board]]"
kind: "public method"
header: "server/src/rules/Board.hpp"
---

# `Board::contains`

> Part of [[Board]] · public method · `server/src/rules/Board.hpp` · `server/src/rules/Board.cpp`

```cpp
bool contains(Hex h) const;
```

Checks q and r against the radius before computing `s`, so extreme ints cannot
overflow. This must be the first check on any hex parsed from a message.

## See also
- [[Board]]
