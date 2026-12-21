---
tags:
  - rules/class
cpp: "Game::Rules::MatchState"
header: "server/src/rules/MatchState.hpp"
source: "server/src/rules/MatchState.cpp"
---

# MatchState

> `Game::Rules::MatchState` · class · `server/src/rules/MatchState.hpp` · `server/src/rules/MatchState.cpp`

**A match after hero select: the two heroes (with upgrades), the score, the initiative, the current round and pending upgrade offers.**

First to `roundWins` round victories (§2.1). What carries across rounds is the
upgrades and the initiative order.

**Not copyable or movable**: the [[RoundState]] holds a reference into `heroes_`.
[[Match]] keeps it behind a `std::unique_ptr`, so the `Match` itself stays movable.

Created by [[Match]] after the second pick; the app reads it via [[Match.state]] for
the score and round number. It does **not** check whose turn it is — [[Match]] does.

## Methods
| Member | Kind | Summary |
|---|---|---|
| [[MatchState.MatchState\|MatchState]] | constructor | Creates seat 0 with `first` at `startA()` and seat 1 with `second` at `startB()`. Seat 0 has the initiative for round 1 (§2.2). |
| [[MatchState.rules\|rules]] | public | The tuning. |
| [[MatchState.seed\|seed]] | public | Match seed; every round seed and offer draw is derived from it. |
| [[MatchState.heroes\|heroes]] | public | Both heroes, kept across rounds. |
| [[MatchState.roundsWon\|roundsWon]] | public | Rounds won per seat. SNAPSHOT `výhry_0`, `výhry_1`. |
| [[MatchState.roundNumber\|roundNumber]] | public | From 1 once the first round started. Draws count as rounds (they are replayed with a new number). |
| [[MatchState.initiative\|initiative]] | public | Seat that takes the first turn of the **next** round. The loser of a round moves first in the next (§2.3). |
| [[MatchState.round\|round]] | public | The current (or just finished) round, `nullptr` before the first. |
| [[MatchState.isOver\|isOver]] | public | A seat reached `roundWins`. |
| [[MatchState.champion\|champion]] | public | The seat that reached `roundWins`, if any. |
| [[MatchState.pendingOffers\|pendingOffers]] | public | Offers waiting for a decision (round end or shrine). May include satisfied 0-pick offers; filter with [[Match.openOffers]]. |
| [[MatchState.findOffer\|findOffer]] | public | A pending offer by id, `nullptr` if none. |
| [[MatchState.startRound\|startRound]] | public | New island and both heroes reset to full health with every ability ready (§2.3). |
| [[MatchState.finishRound\|finishRound]] | public | Scores the finished round and draws both players' upgrade offers (§10.1). |
| [[MatchState.shrineOffer\|shrineOffer]] | public | A shrine pays out the moment it is claimed, mid-round (§10.3): `shrinePicks` of `shrineOffers` Common. |
| [[MatchState.take\|take]] | public | Takes one upgrade from a pending offer and gives it to the offer's player. |
| [[MatchState.addOffer\|addOffer]] | private | Appends an offer with the next id (from 1). `picks` is clamped to the number of choices. |
