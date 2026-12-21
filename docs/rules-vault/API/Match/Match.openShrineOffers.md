---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "private"
header: "server/src/rules/Match.hpp"
---

# `Match::openShrineOffers`

> Part of [[Match]] · private · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
void openShrineOffers(std::vector<Event> &events, std::size_t from);
```

Opens a shrine offer for every `ShrineClaimed` in `events[from..]`.

## See also
- [[Match]]
