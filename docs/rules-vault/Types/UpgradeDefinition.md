---
tags:
  - rules/struct
cpp: "Game::Rules::UpgradeDefinition"
header: "server/src/rules/Upgrades.hpp"
source: "server/src/rules/Upgrades.cpp"
---

# UpgradeDefinition

> `Game::Rules::UpgradeDefinition` · struct · `server/src/rules/Upgrades.hpp` · `server/src/rules/Upgrades.cpp`

**Static catalog entry of an upgrade.**

Get it from [[UpgradeCatalog.upgradeDefinition]]. All strings are literals.

## Fields
| Field | Type | Meaning |
|---|---|---|
| `id` | `UpgradeId` | [[UpgradeId]] |
| `key` | `std::string_view` | `upgrade_id` in the protocol |
| `name / text` | `std::string_view` | display texts |
| `pool` | `UpgradePool` | [[UpgradePool]] |
| `stacks` | `bool` | may be taken any number of times (§10.1) |
| `live` | `bool` | false while the effect is not implemented; never offered then |
