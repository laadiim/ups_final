---
tags:
  - rules/method
  - rules/RoundState
owner: "[[RoundState]]"
kind: "public method"
header: "server/src/rules/RoundState.hpp"
---

# `RoundState::slicesUsed`

> Part of [[RoundState]] · public method · `server/src/rules/RoundState.hpp` · `server/src/rules/RoundState.cpp`

```cpp
int slicesUsed() const;
```

Slices dealt this turn; reset each turn. Cap is `rules().sliceCap`.

## See also
- [[RoundState]]
