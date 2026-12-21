---
tags:
  - rules/method
  - rules/RulesConfig
owner: "[[RulesConfig]]"
kind: "public method"
header: "server/src/rules/RulesConfig.hpp"
---

# `RulesConfig::roundDeadlineTurn`

> Part of [[RulesConfig]] · public method · `server/src/rules/RulesConfig.hpp`

```cpp
constexpr int roundDeadlineTurn() const;
```

Global turn on which the round ends if both heroes stand: `collapseStart + collapseEvery * collapseCount()` (24 by default).

## See also
- [[RulesConfig]]
- [[RoundState.resolveDeadline]]
