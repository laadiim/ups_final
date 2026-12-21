---
tags:
  - rules/method
  - rules/Hex
owner: "[[Hex]]"
kind: "public method"
header: "server/src/rules/Hex.hpp"
---

# `Hex::length`

> Part of [[Hex]] · public method · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

```cpp
int length() const;
```

Distance from the centre: `(|q| + |q+r| + |r|) / 2`.

## Returns
Number of steps from `{0,0}`; equals the ring index the hex sits on.

## See also
- [[Hex]]
- [[HexMath.distance]]
- [[HexMath.ring]]
