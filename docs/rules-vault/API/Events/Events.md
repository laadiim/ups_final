---
tags:
  - rules/api
  - rules/event
---

# Events

```cpp
using Event = std::variant<TurnBegan, TurnEnded, Stepped, Sliced, AbilityUsed, Phased,
                           Petrified, Pushed, Slammed, Fell, Damaged, ShrineClaimed,
                           RingCollapsed, ParityFlipped, RoundEnded, HeroPicked,
                           RoundStarted, OfferOpened, UpgradeTaken, MatchEnded>;
```
> `Game::Rules::Event` · `server/src/rules/Event.hpp`

Everything the rules do, as a flat list in the order it happened ([[Result]]`::events`).
The client animates from these instead of diffing state. `hero`, `seat`, `player` are
all a seat (0 or 1). Every event is comparable with `==` (tests).

**round** events become `EV` lines inside one EVENTS block. **match** events are separate
protocol messages, so a block must be flushed before them — see [[Translating events]].

| Event | Scope | Protocol |
|---|---|---|
| [[TurnBegan]] | round | `EV turn_began <seat> <turn> <mp>` |
| [[TurnEnded]] | round | `EV turn_ended <seat> <turn>` |
| [[Stepped]] | round | `EV stepped <seat> <from> <to> <cost>` |
| [[Sliced]] | round | `EV sliced <attacker> <defender> <raw>` |
| [[AbilityUsed]] | round | `EV ability <seat> <ability_id> <target>` |
| [[Phased]] | round | `EV phased <seat> <from> <through> <to> <cost>` |
| [[Petrified]] | round | `EV petrified <seat>` |
| [[Pushed]] | round | `EV pushed <seat> <from> <to> <hexes>` |
| [[Slammed]] | round | `EV slammed <seat> <into> <damage>` |
| [[Fell]] | round | `EV fell <seat> <into> <landed_on>` |
| [[Damaged]] | round | `EV damaged <seat> <raw> <extra> <wound> <hp_after>` |
| [[ShrineClaimed]] | round | `EV shrine_claimed <seat> <hex>` |
| [[RingCollapsed]] | round | `EV ring_collapsed <radius> <list<hex>>` |
| [[ParityFlipped]] | round | `EV parity <seat> <heel>` |
| [[RoundEnded]] | round | `EV round_ended <winner|-> <reason>`, then after the block `ROUND_RESULT <winner|-> <reason> <w0> <w1>` |
| [[HeroPicked]] | match | `HERO_PICKED <seat> <hero_id>` to both; then `PICK_TURN` for seat 1 or the round start |
| [[RoundStarted]] | match | `ROUND_START <round> <first>` + `SNAPSHOT` to both |
| [[OfferOpened]] | match | `OFFER <id> <picks> <reason> <list<upgrade_id>>` to `player` only; `OPPONENT_CHOOSING <player>` to the other |
| [[UpgradeTaken]] | match | `UPGRADE_TAKEN <seat> <upgrade_id>` + `SNAPSHOT` to both |
| [[MatchEnded]] | match | `MATCH_ENDED <winner> <w0> <w1> <rounds|forfeit>`; room closes, both to lobby |

Values are **absolute** where possible (`TurnBegan.movePoints`, `Damaged.healthAfter`,
positions), so re-applying an event the client already saw in a SNAPSHOT is harmless.
