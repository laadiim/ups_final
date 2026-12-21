---
tags:
  - rules/method
  - rules/Hex
owner: "[[Hex]]"
kind: "public method"
header: "server/src/rules/Hex.hpp"
---

# `Hex::operator<=>`

> Part of [[Hex]] · public method · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

```cpp
constexpr auto operator<=>(const Hex &) const = default;
```

Defaulted three-way comparison: `==`, `!=`, `<`, … compare q, then r.

## Notes
The ordering is what makes `std::map<Hex, …>` work (e.g. [[RoundState.shrines]], [[Movement.reachable]]). It is **not** the protocol's terrain-string order; that one is [[Board.hexes]].

## See also
- [[Hex]]
