---
tags:
  - rules/api
  - rules/guide
---

# Integration guide

How the server's room layer wraps one [[Match]]. Everything here is the network layer's
job; the rules do not know about connections, versions or pauses.

> [!note] Implemented
> This page was written as a plan. The real implementation is
> `server/src/lobby/Room.cpp` (one room) and `server/src/lobby/Lobby.cpp` (parsing and
> dispatch); where they differ from the sketches below, the code wins. Local (hot-seat)
> mode is not implemented yet. The resulting behaviour is in [[Player states (server)]]
> and [[Connection states (server)]]; how it was tested is in [[Server testing]].

## Per room

```cpp
struct Room {
  Game::Rules::Match match;   // one per room, created when the room becomes full
  int version = 0;            // protocol `v`, bumped on every state change
  bool paused = false;        // an outage is in progress (§4.3)
  std::array<Session *, 2> seats;
};
```

- **Seed:** pick one per room (`std::random_device`, time, counter…) and **log it** —
  with the seat-ordered action log it reproduces the match exactly ([[Determinism]]).
- **Seats:** room creator = seat 0, joiner = seat 1 (protocol §6). The rules use the same
  numbers everywhere (`hero`, `seat`, `player` in events).
- `Match` is movable, so it can live in the room by value or in a `unique_ptr`.

## Room start (both seats present)

```
send both: PLAYER 0 …, PLAYER 1 …
send both: PICK_TURN <v> <match.pickTurn()> <match.heroesOffered()>
```

## Handling one request

```cpp
void Room::onAction(int seat, int v, const R::Action &action) {
  if (paused)            return reply(seat, "FAIL PAUSED");          // §9.4 step 1
  if (v != version)      return reply(seat, "FAIL STALE");           // step 2
  R::Result r = match.apply(seat, action);                           // steps 3–6
  if (!r.ok())           return reply(seat, toReply(r.error));       // [[Error mapping]]
  reply(seat, "OK");
  ++version;
  broadcast(r.events);                                               // [[Translating events]]
  afterChange();
}

void Room::afterChange() {
  using P = R::MatchPhase;
  switch (match.phase()) {
  case P::HeroSelect:                                   // seat 1 picks next
    sendBoth("PICK_TURN", version, match.pickTurn(), match.heroesOffered());
    break;
  case P::Playing: {
    int s = *match.seatToAct();
    if (match.openOffers(s).empty())                    // shrine offer blocks OPTIONS
      sendOptions(s, match.options(s));                 // [[Building OPTIONS]]
    break;
  }
  case P::Upgrades: break;                              // offers already sent
  case P::Over:     closeRoom(); break;                 // both back to lobby
  }
}
```

`TAKE` has no `v` in the protocol: skip the STALE check for it, but still answer
`FAIL PAUSED` if the game is paused (decided: `Room::act` does this for every match
action, see [[Known gaps]]). After a successful
`TAKE`, send `UPGRADE_TAKEN` + SNAPSHOT to both, and if the phase is `Playing` and the
seat has no further open offer, OPTIONS to the active seat.

## Forfeit and outages

- `QUIT` / `LEAVE` during a match, or the 60 s grace period running out:
  `match.forfeit(seat)` → one `MatchEnded{other, Forfeit}` → `MATCH_ENDED`, close the room.
- Short outage: set `paused`, tell the opponent `OPPONENT_STATUS offline`. The rules
  are not touched; the `Match` just waits. On resume send a fresh SNAPSHOT and, if it
  is their turn, OPTIONS (plus any open offer again — [[Match.openOffers]]).

## Reconnect / resume

Everything the client needs is reconstructible from queries: [[Building SNAPSHOT]],
[[Match.options]], [[Match.openOffers]] (re-send `OFFER` to the owner), and in hero
select [[Match.pickTurn]] + [[Match.heroesOffered]] + [[Match.pickedHero]].

## Local (hot-seat) mode

Not implemented on the server yet (`--local` only binds to 127.0.0.1 and prints
`PORT <n>`). The plan: same code; the single connection may act for whichever seat [[Match.seatToAct]] reports
(in `Upgrades`, either seat with an open offer).

## Text client as a reference

`server/src/cli/TextUi.cpp` (`agon-cli`) is a working consumer of exactly this API: it
parses commands into [[Action]]s, calls [[Match.apply]], prints events and options. Use
it to try out rules behaviour without a network.
