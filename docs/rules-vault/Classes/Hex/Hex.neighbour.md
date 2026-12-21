---
tags:
  - rules/method
  - rules/Hex
owner: "[[Hex]]"
kind: "public method"
header: "server/src/rules/Hex.hpp"
---

# `Hex::neighbour`

> Part of [[Hex]] · public method · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

```cpp
Hex neighbour(int direction) const;
```

The adjacent hex in direction `direction` (0–5, index into [[kDirections]]).

## Parameters
| Name | Meaning |
|---|---|
| `direction` | 0 = E, 1 = NE, 2 = NW, 3 = W, 4 = SW, 5 = SE |

## Throws
`std::out_of_range` for a direction outside 0–5 (uses `std::array::at`).

## Notes
Never pass a direction index taken from the network without range-checking it first.

## See also
- [[Hex]]
