---
tags:
  - rules/method
  - rules/RoundState
owner: "[[RoundState]]"
kind: "public method"
header: "server/src/rules/RoundState.hpp"
---

# `RoundState::endRound`

> Part of [[RoundState]] · public method · `server/src/rules/RoundState.hpp` · `server/src/rules/RoundState.cpp`

```cpp
void endRound(std::optional<int> winner, RoundEndReason reason, std::vector<Event> &events);
```

Ends the round once; later calls do nothing.

## Events appended
`RoundEnded`.

## Notes
Called by [[Combat.apply]] / [[Combat.drop]] on a knockout and by the deadline.

## See also
- [[RoundState]]
