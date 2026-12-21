---
tags:
  - rules/method
  - rules/Hex
owner: "[[Hex]]"
kind: "specialisation"
header: "server/src/rules/Hex.hpp"
---

# `std::hash<Hex>`

> Part of [[Hex]] · specialisation · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

```cpp
template <> struct std::hash<Game::Rules::Hex>;
```

Packs q and r into one 64-bit number so `Hex` can key `std::unordered_*` containers without collisions.

## See also
- [[Hex]]
