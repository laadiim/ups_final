---
tags:
  - rules/api
  - rules/guide
---

# Parsing network input

[[Match.apply]] is safe for **any** values (it never throws and refuses illegal moves),
but the protocol distinguishes malformed / invalid values (`MALFORMED`,
`INVALID_VALUE`) from rule violations, so parse strictly before building an [[Action]].

| Field | Parse | Invalid → |
|---|---|---|
| `int` | full-string, 32-bit range check (`std::from_chars`) | `MALFORMED` |
| `hex` | `q,r` two ints | `MALFORMED`; off the board → `INVALID_VALUE` via [[Board.contains]] on `match.round()->board()` |
| `hero_id` | [[HeroCatalog.findHero]] | empty → `INVALID_VALUE` |
| `upgrade_id` | [[UpgradeCatalog.findUpgrade]] | empty → `INVALID_VALUE` |
| `offer_id` | int ≥ 1 | negative/zero → `INVALID_VALUE` (unknown ids are `UNKNOWN_OFFER` from the rules) |
| `seat` | comes from the session, never from the message | — |

Never `static_cast` a number into [[HeroId]] / [[UpgradeId]]: the catalog lookups
(`heroDefinition`, `upgradeDefinition`) use `.at()` and would throw on a bad value.
`Match` itself never calls them with unchecked input, but your own code might.

Never call [[HexMath.unitStep]], [[HexMath.pushDirection]], [[Hex.neighbour]],
[[Board.at]] or [[Board.set]] with unvalidated values — they throw.
