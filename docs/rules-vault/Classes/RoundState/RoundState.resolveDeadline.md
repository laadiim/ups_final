---
tags:
  - rules/method
  - rules/RoundState
owner: "[[RoundState]]"
kind: "private"
header: "server/src/rules/RoundState.hpp"
---

# `RoundState::resolveDeadline`

> Part of [[RoundState]] · private · `server/src/rules/RoundState.hpp` · `server/src/rules/RoundState.cpp`

```cpp
void resolveDeadline(std::vector<Event> &events);
```

Deadline turn reached: higher health wins (`Deadline`), equal health is a `Draw`.

## See also
- [[RoundState]]
