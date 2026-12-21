---
tags:
  - rules/enum
---

# Nudge

```cpp
enum class Nudge { Plus, Minus };
```
> Declared in `server/src/rules/Hex.hpp`.

Which side a straight line is moved to when it runs exactly along the border between
two hexes. `Plus` is the default of [[HexMath.line]] and is used for lines and pushes;
[[LineOfSight.isClear]] checks both and only reports blocked if both sides are blocked.
