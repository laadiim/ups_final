---
tags:
  - rules/method
  - rules/Hex
owner: "[[Hex]]"
kind: "public method"
header: "server/src/rules/Hex.hpp"
---

# `Hex::neighbours`

> Part of [[Hex]] · public method · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

```cpp
std::array<Hex, 6> neighbours() const;
```

All six neighbours, in the order of [[kDirections]].

## Returns
Always six hexes, some of which may be off the board.

## See also
- [[Hex]]
