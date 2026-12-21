---
tags:
  - rules/method
  - rules/Hex
owner: "[[Hex]]"
kind: "public method"
header: "server/src/rules/Hex.hpp"
---

# `Hex::isFirstPlayerHalf`

> Part of [[Hex]] · public method · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

```cpp
constexpr bool isFirstPlayerHalf() const;
```

Splits the board into two halves that map onto each other by [[Hex.mirror]]. The
origin is in neither half. Used by the map generator (terrain is generated for
this half and mirrored) and by shrine claiming ([[RoundState.tryClaimShrine]]):
a shrine can only be claimed in the **opponent's** half.

## Notes
Seat 0 starts at `startA() = {-R, R}`, which has r > 0, so it lies in this half.

## See also
- [[Hex]]
