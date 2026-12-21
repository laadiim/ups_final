---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "public method"
header: "server/src/rules/Match.hpp"
---

# `Match::forfeit`

> Part of [[Match]] · public method · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
Result forfeit(int seat);
```

QUIT, LEAVE or a long outage: the other seat wins at once.

## Returns
`WrongPhase` if the match is already over, `NotYourTurn` for a seat outside 0/1, otherwise ok.

## Events appended
`MatchEnded{1 - seat, Forfeit}`.

## Notes
Allowed in every phase including hero select (then [[Match.state]] is still `nullptr`, so the score in MATCH_ENDED is 0 0).

## See also
- [[Match]]
