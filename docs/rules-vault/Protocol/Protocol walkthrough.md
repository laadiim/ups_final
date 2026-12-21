---
tags:
  - protocol/guide
---

# Protocol walkthrough

Two players log in, meet in a room, pick heroes and play the first moves. Message order
taken from a recorded match (`server/tools/play_match.py`). Spec: `shared/protocol.md`,
"Typický průběh"; line-level example of one turn in §15.

```mermaid
sequenceDiagram
    participant A as Client A (seat 0)
    participant S as Server
    participant B as Client B (seat 1)
    A->>S: HELLO 1 0000000000000000 alice
    S-->>A: WELCOME lobby
    A->>S: CREATE
    S-->>A: JOINED 1 0
    B->>S: HELLO 1 0000000000000000 bob
    S-->>B: WELCOME lobby
    B->>S: LIST
    S-->>B: ROOMS 1,1,waiting,alice
    B->>S: JOIN 1
    S-->>B: JOINED 1 1
    S-->>A: OPPONENT_JOINED bob
    S-->>A: PLAYER 0 alice online, PLAYER 1 bob online
    S-->>B: PLAYER 0 alice online, PLAYER 1 bob online
    S-->>A: PICK_TURN 0 0 (offered heroes)
    S-->>B: PICK_TURN 0 0 (offered heroes)
    A->>S: PICK 0 achilles
    S-->>A: OK
    S-->>A: HERO_PICKED 0 achilles, PICK_TURN 1 1 (offered)
    S-->>B: HERO_PICKED 0 achilles, PICK_TURN 1 1 (offered)
    B->>S: PICK 1 heracles
    S-->>B: OK
    S-->>A: HERO_PICKED 1 heracles, ROUND_START 1 0, SNAPSHOT, EVENTS
    S-->>B: HERO_PICKED 1 heracles, ROUND_START 1 0, SNAPSHOT, EVENTS
    S-->>A: OPTIONS 2
    A->>S: STEP 2 -3,4
    S-->>A: OK
    S-->>A: EVENTS 3, OPTIONS 3
    S-->>B: EVENTS 3
    A->>S: END_TURN 3
    S-->>A: OK
    S-->>A: EVENTS 4
    S-->>B: EVENTS 4, OPTIONS 4
    S->>A: PING
    A-->>S: PONG
```

Things to notice:
- `CREATE` and `JOIN` reply `JOINED`; hero select starts as soon as the room is full.
- `SNAPSHOT` and the first `EVENTS` of a round share one version (here 2).
- Only the seat to act gets `OPTIONS` ([[Building OPTIONS]]); the other learns whose
  turn it is from the `turn_began` event ([[Translating events]]).
- After a round: `ROUND_RESULT`, then `OFFER` to each owner and `OPPONENT_CHOOSING` to
  the other, then `TAKE` → `UPGRADE_TAKEN` + `SNAPSHOT`, then the next `ROUND_START` —
  or `MATCH_ENDED` and both are back in the lobby.

See [[Protocol messages]], [[Client game states]].
