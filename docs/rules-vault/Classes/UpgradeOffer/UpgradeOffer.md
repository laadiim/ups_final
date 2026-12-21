---
tags:
  - rules/struct
cpp: "Game::Rules::UpgradeOffer"
header: "server/src/rules/MatchState.hpp"
---

# UpgradeOffer

> `Game::Rules::UpgradeOffer` · struct · `server/src/rules/MatchState.hpp`

**Upgrades drawn for one player, of which they take `picks` (§10.1).**

Announced to the owner as an [[OfferOpened]] event (protocol `OFFER`). Ids are unique within a match.

## Fields
| Field | Type | Meaning |
|---|---|---|
| `id` | `int` | offer id, from 1, unique per match |
| `player` | `int` | seat that owns it |
| `choices` | `std::vector<UpgradeId>` | the upgrades offered |
| `picks` | `int` | how many to take |
| `reason` | `OfferReason` | [[OfferReason]] |
| `taken` | `std::vector<UpgradeId>` | already taken from this offer |

## Methods
| Member | Kind | Summary |
|---|---|---|
| [[UpgradeOffer.satisfied\|satisfied]] | public | `taken.size() >= picks`: the offer is closed. |
