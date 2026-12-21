---
tags:
  - rules/method
  - rules/Hex
owner: "[[Hex]]"
kind: "public method"
header: "server/src/rules/Hex.hpp"
---

# `Hex::toString`

> Part of [[Hex]] · public method · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

```cpp
std::string toString() const;
```

Formats the hex as the protocol does: `q,r`, e.g. `-4,4`.

## Returns
`std::to_string(q) + "," + std::to_string(r)`.

## Notes
This is the `hex` type of protocol §2. Use it when serialising events, OPTIONS and SNAPSHOT.

## See also
- [[Hex]]
