---
tags:
  - rules/class
cpp: "Game::Rules::Match"
header: "server/src/rules/Match.hpp"
source: "server/src/rules/Match.cpp"
---

# Match

> `Game::Rules::Match` · class · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

**The rules as one object. Everything a player may do goes through apply(); everything the app needs to show is a const query.**

`apply()` either refuses with an [[Error]] and changes **nothing**, or carries the
action out and returns the [[Events|events]] that happened. This is the only part of
the rules the network layer (or the text client `agon-cli`) needs to call.

`Match` checks the turn order, the phase of the match and the legality of moves.
**Not** its job: the state version `v`, pausing during an outage, message parsing,
timeouts, nicknames. Those belong to the room / session layer — see
[[Integration guide]].

**Ownership:** non-copyable (holds a `unique_ptr<MatchState>`), movable. One `Match`
per room; it has no global state, so any number of rooms can run side by side on
the single-threaded poll loop.

**Exceptions:** no input to `apply()`, `forfeit()` or the queries throws (see
[[Safety and exceptions]]).

```mermaid
stateDiagram-v2
    [*] --> HeroSelect
    HeroSelect --> Playing : seat 1 picks (RoundStarted)
    Playing --> Upgrades : round won/lost, match not decided (OfferOpened ×2)
    Playing --> Playing : draw → round replayed (RoundStarted)
    Upgrades --> Playing : last offer taken (RoundStarted)
    Playing --> Over : roundWins reached (MatchEnded rounds)
    HeroSelect --> Over : forfeit
    Playing --> Over : forfeit
    Upgrades --> Over : forfeit
```

## Actions
| Member | Kind | Summary |
|---|---|---|
| [[Match.Match\|Match]] | constructor | Creates a match in `HeroSelect`, seat 0 to pick. |
| [[Match.apply\|apply]] | public | Performs one player action, or refuses it without changing anything. |
| [[Match.forfeit\|forfeit]] | public | QUIT, LEAVE or a long outage: the other seat wins at once. |

## Match queries
| Member | Kind | Summary |
|---|---|---|
| [[Match.phase\|phase]] | public | [[MatchPhase]]. SNAPSHOT `MATCH … <fáze>`. |
| [[Match.rules\|rules]] | public | The [[RulesConfig]] in use. |
| [[Match.state\|state]] | public | [[MatchState]] (score, round number, heroes), `nullptr` during hero select. |
| [[Match.round\|round]] | public | The round being played or just finished; `nullptr` during hero select. |
| [[Match.openOffers\|openOffers]] | public | Unsatisfied offers owned by `seat`. |
| [[Match.seatToAct\|seatToAct]] | public | Who should act next: the picker, the active player, or the first seat with an open offer. Empty when over. |
| [[Match.options\|options]] | public | The legal moves of `seat` right now (protocol OPTIONS). |
| [[Match.winner\|winner]] | public | Match winner once `Over`. |
| [[Match.endReason\|endReason]] | public | [[MatchEndReason]] once `Over`. |

## Hero select
| Member | Kind | Summary |
|---|---|---|
| [[Match.pickTurn\|pickTurn]] | public | Seat that picks now (seat 0 first). Meaningful only in `HeroSelect`. PICK_TURN `<seat>`. |
| [[Match.heroesOffered\|heroesOffered]] | public | Heroes the picking seat may choose: playable heroes minus the one the other seat took (no mirror matches). |
| [[Match.pickedHero\|pickedHero]] | public | The hero a seat picked, if any (`seat & 1`). |

## Private
| Member | Kind | Summary |
|---|---|---|
| [[Match.pick\|pick]] | private | Hero select. After seat 1 picks, creates the [[MatchState]] and starts round 1. |
| [[Match.act\|act]] | private | Turn actions, checked in the order of protocol §9.4. |
| [[Match.take\|take]] | private | Takes an upgrade from an offer owned by `seat`. |
| [[Match.startRound\|startRound]] | private | Phase → `Playing`, [[MatchState.startRound]], `RoundStarted`, begin the first turn, open shrine offers. |
| [[Match.openShrineOffers\|openShrineOffers]] | private | Opens a shrine offer for every `ShrineClaimed` in `events[from..]`. |
| [[Match.afterAction\|afterAction]] | private | If the round is over: score it; end the match, or announce offers (→ `Upgrades`), or replay a draw at once. |
| [[Match.endMatch\|endMatch]] | private | Phase → `Over`, records winner and reason, appends `MatchEnded`. |
| [[Match.announceOffer\|announceOffer]] | private | Records the offer's owner and appends `OfferOpened` if it has picks. |

## Private data
| Member | Meaning |
|---|---|
| `seed_`, `rules_` | constructor arguments |
| `phase_` | [[MatchPhase]] |
| `pickTurn_`, `picked_` | hero select |
| `state_` | `unique_ptr<MatchState>`, created after the second pick |
| `offerOwners_` | (offer id, seat) of every offer ever made, to tell a closed offer from an unknown one |
| `winner_`, `endReason_` | set by [[Match.endMatch]] |
