---
tags:
  - protocol/state-machine
---

# Turn states

Turns inside one round, from one client's point of view. Spec §5.4, §9. Rules side:
[[Round flow]].

```mermaid
stateDiagram-v2
    [*] --> OpponentsTurn : EVENTS (opponent's turn_began)
    [*] --> MyTurn : EVENTS (my turn_began) + OPTIONS
    MyTurn --> ShrineOffer : OFFER (shrine)
    ShrineOffer --> MyTurn : last TAKE → SNAPSHOT + OPTIONS
    MyTurn --> MyTurn : STEP / PHASE / ABILITY → OK, EVENTS, OPTIONS
    MyTurn --> OpponentsTurn : END_TURN → OK, EVENTS
    OpponentsTurn --> MyTurn : EVENTS (my turn_began) + OPTIONS
    MyTurn --> [*] : EVENTS (round_ended)
    OpponentsTurn --> [*] : EVENTS (round_ended)
```

- A move may only be sent in **MyTurn**, and only with a target from the latest
  `OPTIONS` ([[Building OPTIONS]]). Two actions on the same `v` (double click): the
  second gets `FAIL STALE` and nothing happens.
- A shrine offer blocks the turn: no `OPTIONS` until it is closed
  ([[Match.openOffers]], [[RoundState.tryClaimShrine]]).
- `END_TURN` resolves end of turn, ring collapse and the next `turn_began` in one
  `EVENTS` block.
