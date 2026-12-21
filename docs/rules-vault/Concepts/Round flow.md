---
tags:
  - rules/concept
---

# Round flow

```mermaid
sequenceDiagram
    participant A as Active seat
    participant M as Match
    participant R as RoundState
    M->>R: startRound → beginTurn (turn 1)
    loop each turn
        A->>M: Step / Phase / UseAbility (any number, while legal)
        M->>R: step / phase / useAbility
        A->>M: EndTurn
        M->>R: endTurn (collapse? deadline?)
        M->>R: beginTurn (other seat: MP, cooldown, parity, shrine)
    end
    R-->>M: RoundEnded (knockout / deadline / draw)
    M->>M: finishRound → offers or next round or MatchEnded
```

- **Refresh** ([[RoundState.beginTurn]]): MP = per-turn + Second's Step (turn 2) + Metis,
  zeroed by Gorgon's Gaze; cooldown −1; Achilles' parity flips; shrine claim.
- **Act**: steps (slices when moving from adjacent to adjacent, max `sliceCap`), one
  ability, Perseus' one phase. No interrupts or reactions.
- **End** ([[RoundState.endTurn]]): MP lost; from turn `collapseStart` (18) every
  `collapseEvery` (2) turns the outer ring falls; at `roundDeadlineTurn()` (24) the round
  ends: more health wins, equal is a draw.
- Between rounds ([[MatchState.finishRound]]): winner +1, loser gets the initiative and
  the bigger offer; a draw is replayed on a new map with no offers.
