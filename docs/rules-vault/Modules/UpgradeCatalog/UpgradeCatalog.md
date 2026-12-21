---
tags:
  - rules/module
cpp: "Game::Rules"
header: "server/src/rules/Upgrades.hpp"
source: "server/src/rules/Upgrades.cpp"
---

# UpgradeCatalog

> `Game::Rules` · module · `server/src/rules/Upgrades.hpp` · `server/src/rules/Upgrades.cpp`

**The 24 upgrades (§10.4, §10.5, §11) and lookups into them.**

## Functions
| Member | Kind | Summary |
|---|---|---|
| [[UpgradeCatalog.upgradeCatalog\|upgradeCatalog]] | public | All upgrade definitions in [[UpgradeId]] order. |
| [[UpgradeCatalog.upgradeDefinition\|upgradeDefinition]] | public | The definition of one upgrade. |
| [[UpgradeCatalog.upgradePool\|upgradePool]] | public | Every upgrade of a pool, in catalog order (live or not). |
| [[UpgradeCatalog.availableTo\|availableTo]] | public | What can still be offered to a player holding `held`: live upgrades of the pool that stack or are not held yet. |
| [[UpgradeCatalog.findUpgrade\|findUpgrade]] | public | Looks an upgrade up by protocol key (e.g. `"sure_footed"`). |
