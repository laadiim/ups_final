---
tags:
  - rules/enum
---

# UpgradePool

```cpp
enum class UpgradePool : std::uint8_t { Common, Greater, Signature };
```
> `Game::Rules::UpgradePool` · `server/src/rules/Upgrades.hpp` · GDD §10

- **Common** (§10.4): shrine offers, round winner offers, 2 of the loser's 4.
- **Greater** (§10.5): only in the round loser's offer.
- **Signature** (§11): one per hero, offered to the loser in place of a Greater until owned.

See [[UpgradeCatalog.upgradePool]], [[UpgradeCatalog.availableTo]], [[MatchState.finishRound]].
