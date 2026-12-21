---
tags:
  - rules/constant
---

# kImpassableCost

```cpp
inline constexpr int kImpassableCost = std::numeric_limits<int>::max();
```
> `server/src/rules/Terrain.hpp`

The move cost of terrain a hero cannot enter. **Never add anything to it**: the sum
overflows (undefined behaviour). Check passability first, or compare to it as
[[Movement.phaseCost]] does.

Returned by [[TerrainRules.moveCost]], [[Board.moveCost]], [[Movement.stepCost]],
[[Movement.phaseCost]].
