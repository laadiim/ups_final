---
tags:
  - client/class
---

# GameModel

```csharp
public sealed class GameModel(int roomId, int mySeat)
```
> `Agon.Net.GameModel` · `client/src/Net/GameModel.cs` · part of [[Client]]

The state of one game as the server described it. [[Session]] creates one per game
(on `JOINED`, `OPPONENT_JOINED` or `WELCOME game`) and feeds it every game message and
block. It holds no rules: it only stores what came over the wire, and the little it
derives is for display.

## What it holds

| Part | Filled from | Notes |
|---|---|---|
| `Players[2]` (nick, online) | `PLAYER`, SNAPSHOT `PLAYER` | |
| hero pick: `PickSeat`, `PickVersion`, `PickOffered`, `Picked[2]` | `PICK_TURN`, `HERO_PICKED` | |
| `Phase`, `RoundNumber`, `Wins`, `WinsNeeded` | SNAPSHOT `MATCH`, `ROUND_START`, `ROUND_RESULT`, `MATCH_ENDED` | `MatchPhase`: `Select`, `Playing`, `Upgrades`, `Over` |
| `Radius`, `SurvivingRadius`, `Terrain` | SNAPSHOT `BOARD`, `EV ring_collapsed` | terrain string in board order ([[Coordinates]]) |
| `Turn`, `Active`, `SlicesUsed`, `SliceCap`, `AbilityUsed`, `TurnsUntilCollapse` | SNAPSHOT `TURN`, `EV turn_began` | |
| `Heroes[2]` (`HeroView`) | SNAPSHOT `HERO`, events | position, HP, MP, cooldown, range, parity, petrified, upgrades |
| `Shrines`, `Markers` | SNAPSHOT `SHRINE` / `MARKER`, `EV shrine_claimed` | |
| `Options` | OPTIONS block | steps, slices, `SlicePreview` per slice, phases, ability targets; null when not your turn |
| `Offers` | `OFFER`, `UPGRADE_TAKEN` | your own open offers; `TakeFromOffer` removes a choice locally after `TAKE` |
| `Opponent` | `OPPONENT_STATUS`, SNAPSHOT | `Online`, `Offline`, `Gone` |
| `Version` | every block and `PICK_TURN` | must never decrease |

`MyTurn` = a snapshot exists, the phase is `Playing`, the round is not over, and
`Active == MySeat`.

## Validation

Every method throws `ProtocolException` on anything wrong; [[Session]] then disconnects
with "The server sent invalid data." Beyond the field checks of `Fields.cs` (types,
ranges, hexes on the board, known hero/upgrade/ability ids, seat 0/1):

- **SNAPSHOT** must have its lines in the spec order: `MATCH`, `PLAYER` ×2 (seat 0 then
  1), `BOARD`, `TURN`, `HERO` ×2, then any `SHRINE`, then any `MARKER`. The terrain
  string must have exactly as many characters as a board of that radius has hexes, all
  from the known set. Everything is parsed first and the state is replaced **whole**
  only if all of it is valid.
- **EVENTS** is also parsed whole before any of it is applied, so a bad last line leaves
  the state untouched. It needs a snapshot first; an empty block is an error; an unknown
  `EV` type is an error. `round_ended` must have a winner exactly when the reason is not
  `draw`.
- **OPTIONS** only when it is my turn and no shrine offer is open. `SLICES` must be a
  subset of `STEPS`, and there must be exactly one `PREVIEW` per slice.
- **`PICK_TURN`** only during hero select, with a non-empty list, for a seat that has
  not picked yet. **`OFFER`** must have at least as many choices as picks.
  **`OPPONENT_CHOOSING`** must name the opponent's seat.
- **Versions**: a block or `PICK_TURN` with a lower `v` than the last one is an error.

> [!note] The one hex that may be off the board
> `EV slammed <seat> <into> <damage>` names the obstacle. When the obstacle is the edge
> of the board, the server sends the hex just outside it (distance `radius + 1`), so the
> client accepts `radius + 1` for that field only. Every other event hex must be on the
> board. Found in a GUI run; written into spec §9.2. See [[Slammed]].

## Applying events

Events carry absolute values where possible ([[Events]]), so applying them is mostly
"set to". Each event also produces an English line for the game log ("X slices for 1.",
"Y takes 3 damage, 7 HP left."). A few things are derived for display between snapshots:

- `turn_began`: sets turn, active seat and MP; decrements the active hero's cooldown,
  clears petrified, and recomputes `TurnsUntilCollapse` with `Catalog.TurnsUntilCollapse`.
- `ability`: sets the cooldown to the hero's full cooldown (from the last SNAPSHOT).
- `ring_collapsed`: the listed hexes become chasm, `SurvivingRadius` = the collapsed
  ring − 1, and the countdown is cleared until the next `turn_began`.

The next SNAPSHOT replaces all of it, so a mistake here can only show a wrong number
until then. It cannot change what the client may send: that comes only from OPTIONS.
