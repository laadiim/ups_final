---
tags:
  - rules/method
  - rules/Random
owner: "[[Random]]"
kind: "free function"
header: "server/src/rules/Random.hpp"
---

# `Game::Rules::mixSeed`

> Part of [[Random]] · free function · `server/src/rules/Random.hpp` · `server/src/rules/Random.cpp`

```cpp
std::uint64_t mixSeed(std::initializer_list<std::uint64_t> values);
```

Free function in `Game::Rules`, documented here because it only exists to feed
[[Random]]. Used as:

- round map: `mixSeed({matchSeed, roundNumber})` in [[MatchState.startRound]]
- round-end offers: `mixSeed({matchSeed, roundNumber, 0x0FFE})` in [[MatchState.finishRound]]
- shrine offers: `mixSeed({matchSeed, roundNumber, player, 0x5417})` in [[MatchState.shrineOffer]]

## See also
- [[Random]]
