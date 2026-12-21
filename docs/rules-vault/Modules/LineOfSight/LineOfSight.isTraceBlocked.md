---
tags:
  - rules/function
  - rules/LineOfSight
owner: "[[LineOfSight]]"
kind: "internal (anonymous namespace)"
header: "server/src/rules/LineOfSight.hpp"
---

# `LineOfSight::isTraceBlocked`

> Part of [[LineOfSight]] · internal (anonymous namespace) · `server/src/rules/LineOfSight.hpp` · `server/src/rules/LineOfSight.cpp`

```cpp
bool isTraceBlocked(const Board &board, Hex from, Hex to, Nudge nudge);
```

One trace: any interior hex blocks sight.

## See also
- [[LineOfSight]]
