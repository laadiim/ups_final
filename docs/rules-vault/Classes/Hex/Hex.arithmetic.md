---
tags:
  - rules/method
  - rules/Hex
owner: "[[Hex]]"
kind: "public method"
header: "server/src/rules/Hex.hpp"
---

# `Hex::operator+ / operator- / operator*`

> Part of [[Hex]] · public method · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

```cpp
constexpr Hex operator+(Hex o) const;
constexpr Hex operator-(Hex o) const;
constexpr Hex operator*(int k) const;
```

Vector arithmetic on hexes. A direction from [[kDirections]] times `n` is a
straight offset of `n` hexes, so `h + kDirections[d] * 2` is two hexes away in
direction `d` (this is how [[Movement.phaseThrough]] finds a pass).

## Notes
No overflow check. Only use on hexes already known to be on the board, or small offsets.

## See also
- [[Hex]]
