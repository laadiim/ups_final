---
tags:
  - rules/class
cpp: "Game::Rules::RoundState"
header: "server/src/rules/RoundState.hpp"
source: "server/src/rules/RoundState.cpp"
---

# RoundState

> `Game::Rules::RoundState` · class · `server/src/rules/RoundState.hpp` · `server/src/rules/RoundState.cpp`

**One round: a board, two heroes and strictly alternating turns with no reactions or interrupts (§7.1).**

The turn counter is **global** (turn 18 is the 18th turn of the round, counting both
players); cooldowns and parity count a hero's **own** turns (§7.3).

The heroes belong to the caller ([[MatchState]] keeps them across rounds); the round
holds a reference, so they must outlive it. The board is owned by value.

**Action contract:** [[RoundState.step]], [[RoundState.phase]] and
[[RoundState.useAbility]] return `Error::None` and append their events, or return an
error and change nothing.

The app reaches a round through [[Match.round]] (const). Everything below is useful
for building SNAPSHOT; the mutating methods are driven by [[Match.apply]] — do not
call them yourself. See [[Round flow]] for the order of a turn.

## Queries
| Member | Kind | Summary |
|---|---|---|
| [[RoundState.RoundState\|RoundState]] | constructor | Starts a round on `board` with `firstPlayer & 1` active. Registers every shrine hex as unclaimed. |
| [[RoundState.board\|board]] | public | The round's [[Board]] (terrain, surviving radius). |
| [[RoundState.rules\|rules]] | public | The board's [[RulesConfig]]. |
| [[RoundState.heroes\|heroes]] | public | Both heroes, index = seat. |
| [[RoundState.hero\|hero]] | public | Hero of a seat. The seat is masked with `& 1`, so any int is safe. |
| [[RoundState.markers\|markers]] | public | Snares and threads on the board ([[Marker]]). Always empty today — no ability places them yet. |
| [[RoundState.firstPlayer\|firstPlayer]] | public | Seat that took the round's first turn (§7.4). |
| [[RoundState.turn\|turn]] | public | Global turn number from 1, counting both players' turns. 0 before the first turn. |
| [[RoundState.active\|active]] | public | Seat whose turn it is. |
| [[RoundState.slicesUsed\|slicesUsed]] | public | Slices dealt this turn; reset each turn. Cap is `rules().sliceCap`. |
| [[RoundState.abilityUsedThisTurn\|abilityUsedThisTurn]] | public | The active hero already used the ability this turn. |
| [[RoundState.shrines\|shrines]] | public | Shrine hexes still on the board and who claimed each (empty optional = unclaimed). SNAPSHOT `SHRINE` lines. |
| [[RoundState.isOver\|isOver]] | public | The round has ended. |
| [[RoundState.winner\|winner]] | public | Winning seat; empty while running or after a draw. |
| [[RoundState.endReason\|endReason]] | public | [[RoundEndReason]] once over. |
| [[RoundState.activeHero\|activeHero]] | public | `heroes()[active()]`. |
| [[RoundState.enemy\|enemy]] | public | The hero who is **not** active. |
| [[RoundState.enemyOf\|enemyOf]] | public | The other hero of a given hero. |
| [[RoundState.turnsUntilCollapse\|turnsUntilCollapse]] | public | Turns left before the next ring falls (0 = falls at the end of this turn); empty once the shore is done (§14). |

## Turn phases (driven by Match)
| Member | Kind | Summary |
|---|---|---|
| [[RoundState.beginTurn\|beginTurn]] | public | Refresh phase (§7.1): starts the next global turn for the active seat. |
| [[RoundState.step\|step]] | public | One step of movement, which is also the basic attack (R2). |
| [[RoundState.phase\|phase]] | public | Winged Sandals: Perseus passes through one boulder (or the Omphalos) to the hex beyond, once per turn. Never a slice. |
| [[RoundState.useAbility\|useAbility]] | public | Uses the active hero's ability on `target`. Abilities cost no MP, only the cooldown (§7.2). |
| [[RoundState.endTurn\|endTurn]] | public | End phase: unspent MP are lost, the shore falls if due, the deadline is checked, the other seat becomes active. |
| [[RoundState.endRound\|endRound]] | public | Ends the round once; later calls do nothing. |

## Private
| Member | Kind | Summary |
|---|---|---|
| [[RoundState.tryClaimShrine\|tryClaimShrine]] | private | Claims the unclaimed shrine the hero stands on, if it is in the **opponent's** half (§10.3). |
| [[RoundState.collapse\|collapse]] | private | The outermost ring falls: shrines and markers on it are removed and heroes on it fall ([[Combat.drop]]). |
| [[RoundState.resolveDeadline\|resolveDeadline]] | private | Deadline turn reached: higher health wins (`Deadline`), equal health is a `Draw`. |
