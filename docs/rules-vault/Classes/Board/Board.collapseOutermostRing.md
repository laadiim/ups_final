---
tags:
  - rules/method
  - rules/Board
owner: "[[Board]]"
kind: "public method"
header: "server/src/rules/Board.hpp"
---

# `Board::collapseOutermostRing`

> Part of [[Board]] · public method · `server/src/rules/Board.hpp` · `server/src/rules/Board.cpp`

```cpp
std::vector<Hex> collapseOutermostRing();
```

The outermost surviving ring falls into the sea and becomes chasm (§8).

## Returns
The lost hexes in [[HexMath.ring]] order, so the caller can remove heroes, shrines and markers. Empty (and nothing changes) when `survivingRadius() <= 1`.

## Side effects
Sets those hexes to `Chasm` and decrements `survivingRadius`.

## See also
- [[Board]]
- [[RoundState.collapse]]
