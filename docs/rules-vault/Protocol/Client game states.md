---
tags:
  - protocol/state-machine
---

# Client game states

What one client sees, and so what it may show and send. Its own connection drops are
handled by [[Client connection states]]; this machine stands still meanwhile and resumes
from `WELCOME` plus the resent state. Spec §5.3. In the [[Client]] it is
`Session.Place` (`Lobby`, `Room`, `Game`) plus [[GameModel]] (`Phase`, `Opponent`).

```mermaid
stateDiagram-v2
    [*] --> Connected : TCP connection
    Connected --> Lobby : HELLO / WELCOME lobby
    Connected --> Game : HELLO / WELCOME game (resume)
    Connected --> [*] : FAIL, BYE

    Lobby --> Lobby : LIST / ROOMS
    Lobby --> Room : CREATE / JOINED id 0
    Lobby --> Game : JOIN / JOINED id 1
    Room --> Lobby : LEAVE / LEFT
    Room --> Game : OPPONENT_JOINED

    state Game {
        [*] --> HeroSelect
        HeroSelect --> Round : second HERO_PICKED, ROUND_START
        Round --> Round : ROUND_RESULT draw, ROUND_START
        Round --> BetweenRounds : ROUND_RESULT, OFFER
        BetweenRounds --> Round : both offers closed, ROUND_START
        --
        [*] --> OpponentOnline
        OpponentOnline --> OpponentOffline : OPPONENT_STATUS offline
        OpponentOffline --> OpponentOnline : OPPONENT_STATUS online
        OpponentOffline --> OpponentGone : OPPONENT_STATUS gone
    }

    Game --> Lobby : MATCH_ENDED
    Game --> Lobby : LEAVE / LEFT, MATCH_ENDED forfeit
    Lobby --> [*] : QUIT / BYE QUIT
    Game --> [*] : QUIT / BYE QUIT
```

- **Game** has two independent parts: the match phase ([[MatchPhase]]) and whether the
  opponent is reachable. In **OpponentOffline** the game is paused: show that the
  opponent is unreachable and the seconds left, send no moves.
- `OPPONENT_STATUS gone` is always followed by `MATCH_ENDED … forfeit`.
- `MATCH_ENDED` can arrive in any phase: `rounds` after the deciding round, `forfeit`
  at any time.
- Inside **Round** the turns follow [[Turn states]].
- A draw is replayed with no limit — see [[Known gaps]].
- The client goes to **Lobby** at once on `MATCH_ENDED` (and sends `LIST`), but keeps
  showing the result over the last board until the player clicks "Back to lobby". After
  `LEFT` in a game it is already in the lobby and still accepts the `MATCH_ENDED …
  forfeit` that follows, to show the result ([[Session]]).
