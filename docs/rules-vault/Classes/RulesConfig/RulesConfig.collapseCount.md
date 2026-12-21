---
tags:
  - rules/method
  - rules/RulesConfig
owner: "[[RulesConfig]]"
kind: "public method"
header: "server/src/rules/RulesConfig.hpp"
---

# `RulesConfig::collapseCount`

> Part of [[RulesConfig]] · public method · `server/src/rules/RulesConfig.hpp`

```cpp
constexpr int collapseCount() const;
```

How many rings fall: `boardRadius - 1` (the innermost ring never falls). 3 by default.

## See also
- [[RulesConfig]]
