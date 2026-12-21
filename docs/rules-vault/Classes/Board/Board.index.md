---
tags:
  - rules/method
  - rules/Board
owner: "[[Board]]"
kind: "private"
header: "server/src/rules/Board.hpp"
---

# `Board::index`

> Part of [[Board]] · private · `server/src/rules/Board.hpp` · `server/src/rules/Board.cpp`

```cpp
std::optional<std::size_t> index(Hex h) const;
```

Position of the hex in the internal vectors, empty if off the board. Basis of [[Board.contains]].

## See also
- [[Board]]
