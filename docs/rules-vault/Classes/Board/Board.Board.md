---
tags:
  - rules/method
  - rules/Board
owner: "[[Board]]"
kind: "constructor"
header: "server/src/rules/Board.hpp"
---

# `Board::Board`

> Part of [[Board]] · constructor · `server/src/rules/Board.hpp` · `server/src/rules/Board.cpp`

```cpp
explicit Board(const RulesConfig &rules = RulesConfig{});
```

Open board of radius `rules.boardRadius` with the Omphalos in the middle.

## Parameters
| Name | Meaning |
|---|---|
| `rules` | copied; supplies the radius and scree cost |

## See also
- [[Board]]
