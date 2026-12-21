---
tags:
  - rules/method
  - rules/Hex
owner: "[[Hex]]"
kind: "public method"
header: "server/src/rules/Hex.hpp"
---

# `Hex::mirror`

> Part of [[Hex]] · public method · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

```cpp
constexpr Hex mirror() const;
```

Point reflection through the centre: `{-q, -r}`. The board is half-turn symmetric.

## See also
- [[Hex]]
- [[MapGenerator.mirrorFirstHalf]]
