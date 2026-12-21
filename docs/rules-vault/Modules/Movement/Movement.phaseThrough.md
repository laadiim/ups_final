---
tags:
  - rules/function
  - rules/Movement
owner: "[[Movement]]"
kind: "public function"
header: "server/src/rules/Movement.hpp"
---

# `Movement::phaseThrough`

> Part of [[Movement]] · public function · `server/src/rules/Movement.hpp` · `server/src/rules/Movement.cpp`

```cpp
std::optional<Hex> phaseThrough(Hex from, Hex to);
```

The hex between `from` and `to` if they are exactly two apart in a straight line.

## See also
- [[Movement]]
