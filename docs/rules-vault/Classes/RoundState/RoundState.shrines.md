---
tags:
  - rules/method
  - rules/RoundState
owner: "[[RoundState]]"
kind: "public method"
header: "server/src/rules/RoundState.hpp"
---

# `RoundState::shrines`

> Part of [[RoundState]] · public method · `server/src/rules/RoundState.hpp` · `server/src/rules/RoundState.cpp`

```cpp
const std::map<Hex, std::optional<int>> &shrines() const;
```

Shrine hexes still on the board and who claimed each (empty optional = unclaimed). SNAPSHOT `SHRINE` lines.

## Notes
Shrines on a collapsed ring are removed from the map.

## See also
- [[RoundState]]
