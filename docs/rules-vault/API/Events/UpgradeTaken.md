---
tags:
  - rules/api
  - rules/event
---

# UpgradeTaken

```cpp
struct UpgradeTaken { int player; int offerId; UpgradeId upgrade; };
```
> `Game::Rules::UpgradeTaken` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · its own protocol message

An upgrade was taken from an offer.

**Protocol:** `UPGRADE_TAKEN <seat> <upgrade_id>` + `SNAPSHOT` to both

**Emitted by:** [[Match.take]]
