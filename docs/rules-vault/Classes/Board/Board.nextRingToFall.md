---
tags:
  - rules/method
  - rules/Board
owner: "[[Board]]"
kind: "public method"
header: "server/src/rules/Board.hpp"
---

# `Board::nextRingToFall`

> Part of [[Board]] · public method · `server/src/rules/Board.hpp` · `server/src/rules/Board.cpp`

```cpp
std::vector<Hex> nextRingToFall() const;
```

The ring due to fall next, so the client can show it a full turn in advance (§14).

## Returns
`ring(survivingRadius())`, or empty once only the innermost ring is left.

## See also
- [[Board]]
- [[RoundState.turnsUntilCollapse]]
