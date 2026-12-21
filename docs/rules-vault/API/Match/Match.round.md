---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "public method"
header: "server/src/rules/Match.hpp"
---

# `Match::round`

> Part of [[Match]] · public method · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
const RoundState *round() const;
```

The round being played or just finished; `nullptr` during hero select.

## Notes
In `Upgrades` it is the finished round (useful for the last board). Main source for SNAPSHOT — see [[Building SNAPSHOT]].

## See also
- [[Match]]
