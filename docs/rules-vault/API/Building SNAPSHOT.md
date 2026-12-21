---
tags:
  - rules/api
  - rules/guide
---

# Building SNAPSHOT

Every SNAPSHOT line (protocol §9.1) maps to queries. Get `const R::MatchState *st = match.state();`
and `const R::RoundState *r = match.round();` (both `nullptr` during hero select).

| Line | Source |
|---|---|
| `SNAPSHOT_BEGIN <v>` | room's version counter |
| `MATCH <round> <w0> <w1> <need> <phase>` | [[MatchState.roundNumber]], [[MatchState.roundsWon]], `rules().roundWins`, [[MatchPhase]] → `select/playing/upgrades/over` |
| `PLAYER <seat> <nick> <online/offline>` | session layer |
| `BOARD <radius> <surviving> <terrain>` | [[Board.radius]], [[Board.survivingRadius]], terrain string below |
| `TURN <turn> <active> <slices> <max> <ability_used> <until_collapse>` | [[RoundState.turn]], [[RoundState.active]], [[RoundState.slicesUsed]], `rules().sliceCap`, [[RoundState.abilityUsedThisTurn]], [[RoundState.turnsUntilCollapse]] (`-` if empty) |
| `HERO <seat> <hero_id> <pos> <hp> <max_hp> <mp> <mp_per_turn> <cd_left> <cd> <range> <parity> <petrified> <upgrades>` | [[HeroState]]: `definition().key`, `position`, `health`, [[HeroState.maxHealth]], `mp`, [[HeroState.mpPerTurn]], `cooldownRemaining`, [[HeroState.abilityCooldown]], [[HeroState.abilityRange]], parity, `affectedByGorgonsGaze`, [[HeroState.upgrades]] (keys via [[UpgradeCatalog.upgradeDefinition]]) |
| `SHRINE <hex> <owner>` | [[RoundState.shrines]] |
| `MARKER <hex> <kind> <owner>` | [[RoundState.markers]] |

Parity: `h.definition().passive != HeroPassive::IchorAndHeel ? "-" : (h.inHeel() ? "heel" : "ichor")`.

## Terrain string

```cpp
char terrainChar(R::Terrain t) {
  switch (t) {
  case R::Terrain::Open:     return '.';
  case R::Terrain::Scree:    return 's';
  case R::Terrain::Boulder:  return 'b';
  case R::Terrain::Chasm:    return 'c';
  case R::Terrain::Shrine:   return 'h';
  case R::Terrain::Omphalos: return 'o';
  }
  return 'c';
}

std::string terrainString(const R::Board &b) {
  std::string s;
  s.reserve(b.count());
  for (R::Hex h : b.hexes()) s += terrainChar(b.at(h));   // hexes() is already in protocol order
  return s;
}
```

A claimed shrine stays `h` in the string; ownership is in the `SHRINE` lines.
