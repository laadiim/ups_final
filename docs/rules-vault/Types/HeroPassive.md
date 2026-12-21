---
tags:
  - rules/enum
---

# HeroPassive

```cpp
enum class HeroPassive : std::uint8_t {
  None, IchorAndHeel, NemeanHide, WingedSandals, Metis,
  SwiftOfFoot, TowerShield, MinotaurSlayer, LyresEcho,
};
```
> `Game::Rules::HeroPassive` · `server/src/rules/Heroes.hpp` · GDD §11

| Passive | Hero | Effect | Where implemented |
|---|---|---|---|
| `IchorAndHeel` | Achilles | parity flips each own turn; Heel doubles damage taken, Ichor zeroes it | [[HeroState.inHeel]], [[RoundState.beginTurn]] (`ParityFlipped`) |
| `NemeanHide` | Heracles | -1 to all damage taken, min 1 | [[HeroState.reductions]] |
| `WingedSandals` | Perseus | scree costs 1; once per turn pass through a boulder | [[HeroState.screeCost]], [[Movement.canPhase]] |
| `Metis` | Odysseus | +1 MP for a turn begun not adjacent to the enemy | [[RoundState.beginTurn]] |
| `SwiftOfFoot` | Atalanta | +1 MP per turn | [[HeroState.mpPerTurn]] |
| `TowerShield` | Ajax | never pushed more than 1, no slam | [[HeroState.maxPush]], [[HeroState.immuneToSlam]] |
| `MinotaurSlayer` | Theseus | not implemented | — |
| `LyresEcho` | Orpheus | not implemented | — |
