---
tags:
  - rules/function
  - rules/Movement
owner: "[[Movement]]"
kind: "public function"
header: "server/src/rules/Movement.hpp"
---

# `Movement::legalSlices`

> Part of [[Movement]] · public function · `server/src/rules/Movement.hpp` · `server/src/rules/Movement.cpp`

```cpp
std::vector<Hex> legalSlices(const RoundState &round, const HeroState &hero);
```

§13.4: steps that would be slices — from a hex adjacent to the enemy to another one adjacent to them, while the slice cap is not spent. At most two.

## Notes
A subset of [[Movement.legalSteps]]. OPTIONS `SLICES`.

## See also
- [[Movement]]
