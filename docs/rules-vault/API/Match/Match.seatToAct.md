---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "public method"
header: "server/src/rules/Match.hpp"
---

# `Match::seatToAct`

> Part of [[Match]] · public method · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
std::optional<int> seatToAct() const;
```

Who should act next: the picker, the active player, or the first seat with an open offer. Empty when over.

## Notes
In `Upgrades` **both** seats may take concurrently; `seatToAct` only reports the first. In `Playing` with a shrine offer open it is still the active seat (the offer is always theirs).

## See also
- [[Match]]
