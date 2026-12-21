---
tags:
  - rules/method
  - rules/RoundState
owner: "[[RoundState]]"
kind: "private"
header: "server/src/rules/RoundState.hpp"
---

# `RoundState::collapse`

> Part of [[RoundState]] · private · `server/src/rules/RoundState.hpp` · `server/src/rules/RoundState.cpp`

```cpp
void collapse(std::vector<Event> &events);
```

The outermost ring falls: shrines and markers on it are removed and heroes on it fall ([[Combat.drop]]).

## Events appended
`RingCollapsed`, then `Fell` + `Damaged` per hero on the ring, maybe `RoundEnded`.

## See also
- [[RoundState]]
