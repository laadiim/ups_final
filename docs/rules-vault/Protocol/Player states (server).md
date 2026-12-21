---
tags:
  - protocol/state-machine
---

# Player states (server)

One player (`session::Player`), identified by nickname, owned by `lobby::Lobby`. Created
by the first `HELLO` with a new nick; survives a dropped connection during a game. Spec
§5.2, §4.3.

```mermaid
stateDiagram-v2
    [*] --> InLobby : HELLO with a new nick / WELCOME lobby
    InLobby --> InRoom : CREATE / JOINED id 0
    InLobby --> InGame : JOIN / JOINED id 1
    InRoom --> InLobby : LEAVE / LEFT, room closes
    InRoom --> InLobby : HELLO from another connection / WELCOME lobby, room closes
    InRoom --> InGame : opponent JOIN / OPPONENT_JOINED
    InGame --> InGame : HELLO from another connection / WELCOME game, state resent
    InGame --> InLobby : MATCH_ENDED (played out, or either side forfeits)
    InGame --> Offline : connection lost / opponent gets OPPONENT_STATUS offline 60
    Offline --> InGame : HELLO / WELCOME game, state resent, opponent gets online
    Offline --> Removed : 60 s / opponent gets OPPONENT_STATUS gone, MATCH_ENDED forfeit
    Offline --> Removed : match ended otherwise (opponent left or timed out first)
    InLobby --> Removed : QUIT or connection lost
    InRoom --> Removed : QUIT or connection lost, room closes
    InGame --> Removed : QUIT / forfeit, opponent back to lobby
    Removed --> [*]
```

- **InGame** covers hero select, rounds and the upgrade phase; the pause applies in all
  of them (`Room::paused()`).
- **The game is paused** while at least one seat is Offline: no `OPTIONS` are sent and
  every match action (`PICK`, `STEP`, `PHASE`, `ABILITY`, `END_TURN`, `TAKE`) gets
  `FAIL PAUSED` (`Room::act`). The rules ([[Match]]) are not touched; they just wait.
- **Both offline:** each has their own 60 s (`Player::goneAt`). Whoever runs out first
  forfeits (`Room::tick`). The other wins but, being offline with no room, is removed
  too and starts in the lobby on return.
- **Removed** players are forgotten (`Lobby::reap`); the next `HELLO` with that nick
  creates them again, in the lobby.
- The player limit counts every state except Removed — Offline players included.
- Resume sends: in hero select `PLAYER` ×2, `HERO_PICKED` for each pick, `PICK_TURN`;
  otherwise `SNAPSHOT`, any open `OFFER` (with what is left of it), `OPTIONS` if it is
  their turn, and `OPPONENT_STATUS … offline <s>` if the opponent is still away
  (`Room::onOnline`).

See [[Connection states (server)]] for what makes a connection close, and
[[Integration guide]] for how the room wraps [[Match]].

Tested over real sockets: [[Server testing]] (`kill_and_resume`, the DROP/REJECT scenarios, `long_outage_forfeit`, `both_offline`, `leave_and_quit_mid_game`).
