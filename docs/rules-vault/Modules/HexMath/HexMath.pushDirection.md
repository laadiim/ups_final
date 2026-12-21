---
tags:
  - rules/function
  - rules/HexMath
owner: "[[HexMath]]"
kind: "public function"
header: "server/src/rules/Hex.hpp"
---

# `Game::Rules::pushDirection`

> Part of [[HexMath]] · public function · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

```cpp
Hex pushDirection(Hex source, Hex target);
```

Used by ranged abilities ([[BowOfIthaca.execute]], [[GorgonsGaze.execute]]) and
the throw ([[HerculeanThrow.execute]]), where source and target need not be in a
straight hex line.

## Returns
One of [[kDirections]].

## Throws
`std::invalid_argument` if `source == target`.

## See also
- [[HexMath]]
