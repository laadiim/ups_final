---
tags:
  - rules/api
  - rules/guide
---

# Safety and exceptions

The server rule: *a bad message from one client must never take the server down.*

**Never throw for any input:** [[Match.apply]], [[Match.forfeit]], every `Match` query,
[[Board.contains]], [[Board.terrainAt]], [[Board.isPassable]], [[Movement.canStep]],
[[HeroCatalog.findHero]], [[UpgradeCatalog.findUpgrade]], [[Random.next]].

**Throw on misuse (bugs, not bad input):**

| Function | Throws | When |
|---|---|---|
| [[Board.at]], [[Board.set]] | `std::out_of_range` | hex off the board |
| [[Hex.neighbour]] | `std::out_of_range` | direction outside 0–5 |
| [[HexMath.unitStep]] | `std::invalid_argument` | not adjacent |
| [[HexMath.pushDirection]] | `std::invalid_argument` | source == target |
| [[HeroCatalog.heroDefinition]], [[UpgradeCatalog.upgradeDefinition]] | `std::out_of_range` | invalid enumerator |
| [[UnimplementedAbility.execute]] | `std::logic_error` | always (unreachable through the rules) |

Recommendation: still wrap the per-message handler of the poll loop in a
`try { … } catch (const std::exception &e)` that logs and drops/strikes the offending
connection. If it ever fires from inside `Match`, it is a rules bug — the match state
may be half-updated, so end that room rather than continue it.

**Memory:** no raw owning pointers; `Match` owns everything through values and one
`unique_ptr`.

**Threads:** none, no shared mutable statics (catalogs and ability objects are
`const`). Rooms are independent.
