---
tags:
  - rules/method
  - rules/Board
owner: "[[Board]]"
kind: "public method"
header: "server/src/rules/Board.hpp"
---

# `Board::nearestFreeHex`

> Part of [[Board]] · public method · `server/src/rules/Board.hpp` · `server/src/rules/Board.cpp`

```cpp
std::optional<Hex> nearestFreeHex(Hex from, const std::vector<Hex> &occupied = {}) const;
```

Ties are broken by (distance from `from`, distance from centre, q, r), so the result
is deterministic. The GDD lets the falling player choose among equal hexes; that
choice is not offered yet.

## Returns
Empty if no passable free hex exists.

## See also
- [[Board]]
- [[Combat.resolve]]
- [[Combat.drop]]
