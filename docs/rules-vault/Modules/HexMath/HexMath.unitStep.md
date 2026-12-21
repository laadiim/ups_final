---
tags:
  - rules/function
  - rules/HexMath
owner: "[[HexMath]]"
kind: "public function"
header: "server/src/rules/Hex.hpp"
---

# `Game::Rules::unitStep`

> Part of [[HexMath]] · public function · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

```cpp
Hex unitStep(Hex from, Hex to);
```

The direction (one of [[kDirections]]) from a hex to an adjacent hex: `to - from`.

## Throws
`std::invalid_argument` if the hexes are not adjacent.

## Notes
Only called by the rules with hexes they already know are adjacent, so a throw means a bug in the rules, not bad client input. Do not call it with unvalidated input.

## See also
- [[HexMath]]
