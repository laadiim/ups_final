---
tags:
  - rules/function
  - rules/UpgradeCatalog
owner: "[[UpgradeCatalog]]"
kind: "public function"
header: "server/src/rules/Upgrades.hpp"
---

# `Game::Rules::availableTo`

> Part of [[UpgradeCatalog]] · public function · `server/src/rules/Upgrades.hpp` · `server/src/rules/Upgrades.cpp`

```cpp
std::vector<UpgradeId> availableTo(UpgradePool pool, const std::vector<UpgradeId> &held);
```

What can still be offered to a player holding `held`: live upgrades of the pool that stack or are not held yet.

## Notes
The C# version also offered non-live upgrades (which then did nothing); the port leaves them out.

## See also
- [[UpgradeCatalog]]
- [[MatchState.finishRound]]
- [[MatchState.shrineOffer]]
