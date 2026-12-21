# Agon network protocol

Version: **1**

The contract between `agon-server` (C++) and `agon-client` (Godot/C#). The server is the
only rules engine: it validates every action, resolves it, and tells clients what happened.
The client renders state, sends what the player wants to do, and draws the legal options
the server gives it. It never computes rules itself.

Local multiplayer uses the same protocol against a server the client starts itself
(see [Local mode](#7-local-mode)).

---

## 1. Transport and framing

- TCP. Default port **4242**, configurable on the server command line.
- ASCII text, one message per line, terminated by `\n`. The server also accepts `\r\n`.
- Maximum line length: **4096 bytes** including the terminator. Longer lines are a protocol
  violation, and the connection is closed without reading the rest.
- A message is a **command** followed by zero or more **fields**, separated by single
  spaces. Commands are upper case. No field ever contains a space.
- Empty lines are ignored.

Some server messages are **blocks**: a `<NAME>_BEGIN` line, a fixed set of line types, and a
`<NAME>_END` line. A block is applied atomically. The client must not act on a partial block.
Lines that would be blocks are never interleaved with other messages.

## 2. Value encoding

| Type     | Encoding                            | Example           |
| -------- | ----------------------------------- | ----------------- |
| int      | decimal, optional leading `-`       | `-3`              |
| bool     | `0` or `1`                          | `1`               |
| optional | the value, or `-` for none          | `-`               |
| hex      | axial `q,r`                         | `-4,4`            |
| list     | items joined by `;`, `-` when empty | `1,0;0,1` / `-`   |
| id       | lower-case `[a-z0-9_]+`             | `myrmidon_charge` |
| nickname | `[A-Za-z0-9_-]{1,16}`               | `laadim`          |
| token    | 32 lower-case hex characters        | `9f2c…`           |
| seat     | `0` or `1`; also the hero index     | `1`               |

Hero, ability and upgrade ids are the ids in `shared/data`. The protocol never carries
names or rule text; the client looks those up locally by id.

**Terrain string.** A board is sent as one character per hex, in canonical order:
`q` ascending from `-radius` to `radius`, then `r` ascending within each `q`, i.e. exactly
the order of `Hex.Range(radius)`. Length is `3·radius·(radius+1) + 1` (61 for radius 4).

| Char | Terrain                           |
| ---- | --------------------------------- |
| `.`  | open                              |
| `s`  | scree                             |
| `b`  | boulder                           |
| `c`  | chasm (including collapsed shore) |
| `h`  | shrine                            |
| `o`  | Omphalos                          |

## 3. Message classes and replies

Every client request gets **exactly one** direct reply: its success reply (listed with
each request), `FAIL`, or `ERROR`. Broadcasts to other clients are separate from that.

- `FAIL <code>`: the request was well formed and allowed in this state, but refused
  (room full, illegal move, stale state). Not penalised.
- `ERROR <code>`: protocol violation (unparseable line, unknown command, a command not
  allowed in the current state). Each one is a **strike**. On the **3rd strike** the
  server sends `BYE PROTOCOL` and closes the connection.

Codes are listed in [§12](#12-error-codes).

## 4. Connection lifecycle

```
connect → HELLO → (lobby | local) → room → hero select → match → room → …
                ↘ RESUME → straight back to where the session was
```

### 4.1 Handshake

The client speaks first and must send `HELLO` or `RESUME` within **5 s**, or the server
closes the connection.

```
C: HELLO <protocol_version> <data_hash> <nickname>
S: WELCOME <token>
```

- `protocol_version` is the integer at the top of this document. On mismatch:
  `FAIL VERSION_MISMATCH <server_version>`, then the server closes.
- `data_hash` identifies the shared data both sides loaded (see [§13](#13-data-hash)).
  On mismatch: `FAIL DATA_MISMATCH <server_hash>`, then the server closes.
- `token` identifies the session for reconnecting. Keep it in memory for the lifetime of
  the session; it is invalidated when the session ends.

### 4.2 Heartbeat

- The server sends `PING` every **5 s** of silence on a connection. The client answers
  `PONG`. The client may also send `PING`, and the server answers `PONG`.
- Any received line counts as a sign of life.
- Either side treats **15 s** without receiving anything as a dead connection and closes it.

### 4.3 Disconnect and reconnect

When a client's connection drops while it is in a room, its session is kept for a
**grace period of 60 s**.

```
S→opponent: OPPONENT_STATUS disconnected <grace_seconds_left>
```

The game is paused: no actions are accepted from the opponent while it waits.
To return, the client opens a new connection and sends:

```
C: RESUME <protocol_version> <data_hash> <token>
S: RESUMED <seat>
S: SNAPSHOT block                    (§9.1)
S: any pending OFFER for this seat   (§10)
S: OPTIONS block, if it is this seat's turn   (§9.3)
S→opponent: OPPONENT_STATUS connected
```

`FAIL BAD_TOKEN` if the token is unknown or expired, after which the client starts over
with `HELLO`. If the grace period runs out, the remaining player wins by forfeit
(`MATCH_ENDED … FORFEIT`, §11). In the lobby, or in a room with no match running, the
session is simply dropped.

A `RESUME` for a session whose old connection still looks alive takes over: the old
connection is closed with `BYE REPLACED`.

### 4.4 Leaving

```
C: QUIT
S: BYE QUIT
```

The server then closes. Quitting during a match is an immediate forfeit. Closing the
socket without `QUIT` is treated as a disconnect (§4.3), not a quit.

## 5. Lobby

Available after `WELCOME`, while not in a room.

| Client           | Success reply             |
| ---------------- | ------------------------- |
| `LIST`           | `ROOMS <list of room>`    |
| `CREATE`         | `JOINED <room_id> <seat>` |
| `JOIN <room_id>` | `JOINED <room_id> <seat>` |

A `room` in the `ROOMS` list is `<room_id>,<players>,<state>`, where `players` is `1` or
`2` and `state` is `waiting` or `playing`. Example: `ROOMS 3,1,waiting;5,2,playing`.

`JOIN` failures: `FAIL NO_SUCH_ROOM`, `FAIL ROOM_FULL`.

## 6. Room

| Client  | Success reply |
| ------- | ------------- |
| `LEAVE` | `LEFT`        |

Broadcasts to the other occupant:

```
S: OPPONENT_JOINED <nickname>
S: OPPONENT_LEFT
```

The room creator is seat `0`. When the second player joins, hero select starts
immediately (§8). After `MATCH_ENDED` both players stay in the room, and hero select
starts again when both send `REMATCH`:

| Client    | Success reply |
| --------- | ------------- |
| `REMATCH` | `OK`          |

`LEAVE` during a match is a forfeit, like `QUIT`.

## 7. Local mode

Local multiplayer: both seats on one connection, against a server the client starts itself.

1. The client starts the server: `agon-server --local --port 0`.
2. With `--local` the server binds to `127.0.0.1` only, accepts exactly one connection,
   and prints one line to stdout once it is listening: `PORT <n>`.
3. The client connects, sends `HELLO` as usual, then:

```
C: LOCAL
S: JOINED <room_id> 0
```

The connection now holds **both seats**. Everything below applies unchanged, except:

- The server accepts each seat-bound request (`PICK`, actions, `TAKE`) from this
  connection whenever that seat is the one expected to act.
- Messages addressed to either seat go to this connection. Hidden information (the
  opponent's upgrade offer) is therefore visible; the client hides it during the
  pass-the-device screen.
- There is no grace period. When the connection closes, the server exits.

`LOCAL` on a server not started with `--local`: `FAIL LOCAL_ONLY`. Any lobby command on a
`--local` server other than `LOCAL`: `FAIL LOCAL_ONLY`.

## 8. Hero select

Seat `0` picks first. Picking second is an information advantage, and the first picker is
paid for it by taking the first turn of round 1 (GDD §2.2).

```
S→both: PICK_TURN <seat> <list of hero_id>       available heroes
C:      PICK <hero_id>                           from the seat named in PICK_TURN
S:      OK
S→both: HERO_PICKED <seat> <hero_id>
```

followed by `PICK_TURN` for seat `1`, then the match starts (§9).

`FAIL HERO_UNAVAILABLE` if the hero is not in the offered list. The list contains only
heroes the server has fully implemented, so it decides what is playable, not the client.

## 9. Match

The round loop:

```
ROUND_START → SNAPSHOT → [ turn: EVENTS (turn began) → OPTIONS → actions … ] … → round over
            → ROUND_RESULT → upgrade offers → next ROUND_START, or MATCH_ENDED
```

### 9.1 Round start and snapshots

```
S→both: ROUND_START <round_number> <first_seat>
S→both: SNAPSHOT block
```

A `SNAPSHOT` is the complete visible state. It is sent at every round start, after
`RESUMED`, and after every upgrade is taken (stats change). The client replaces its state
with it wholesale.

```
SNAPSHOT_BEGIN <v>
MATCH <round_number> <wins_0> <wins_1> <round_wins_needed> <phase>
BOARD <radius> <surviving_radius> <terrain_string>
TURN <turn> <active_seat> <slices_used> <slice_cap> <ability_used:bool> <turns_until_collapse:optional>
HERO <seat> <hero_id> <pos:hex> <hp> <max_hp> <mp> <mp_per_turn> <cooldown_left> <cooldown> <ability_range> <parity> <petrified:bool> <upgrades:list of id>
HERO …                                       (exactly two HERO lines, seat 0 then seat 1)
SHRINE <where:hex> <claimed_by:optional seat>   (zero or more)
MARKER <where:hex> <kind:id> <owner:seat>       (zero or more)
SNAPSHOT_END
```

- `v` is the **state version**. It goes up by one every time the match state changes,
  and every block carries it. Actions quote it (§9.4).
- `phase` is one of `select`, `playing`, `upgrades`, `over`.
- `parity` is `heel`, `ichor`, or `-` for heroes without one.
- `upgrades` can repeat an id: stacking upgrades appear once per copy.
- The full rules numbers (scree cost, damage pipeline…) are not sent. The client does not
  need them, because the server sends legal options and damage previews.

### 9.2 Events

Every change during a round reaches both clients as an `EVENTS` block, in the order it
was resolved. The client animates the events in order and applies them to its copy of
the state.

```
EVENTS_BEGIN <v>
EV <type> <fields…>
…
EVENTS_END
```

| `EV` type        | Fields                                            | Core record     |
| ---------------- | ------------------------------------------------- | --------------- |
| `turn_began`     | `<seat> <turn> <mp>`                              | `TurnBegan`     |
| `turn_ended`     | `<seat> <turn>`                                   | `TurnEnded`     |
| `parity`         | `<seat> <heel:bool>`                              | `ParityFlipped` |
| `stepped`        | `<seat> <from:hex> <to:hex> <cost>`               | `Stepped`       |
| `phased`         | `<seat> <from:hex> <through:hex> <to:hex> <cost>` | `Phased`        |
| `sliced`         | `<attacker> <defender> <raw>`                     | `Sliced`        |
| `ability`        | `<seat> <ability_id> <target:hex>`                | `AbilityUsed`   |
| `petrified`      | `<seat>`                                          | `Petrified`     |
| `pushed`         | `<seat> <from:hex> <to:hex> <hexes>`              | `Pushed`        |
| `slammed`        | `<seat> <into:hex> <damage>`                      | `Slammed`       |
| `fell`           | `<seat> <into:hex> <landed_on:hex>`               | `Fell`          |
| `damaged`        | `<seat> <raw> <extra> <wound> <hp_after>`         | `Damaged`       |
| `shrine_claimed` | `<seat> <where:hex>`                              | `ShrineClaimed` |
| `ring_collapsed` | `<radius> <hexes:list of hex>`                    | `RingCollapsed` |
| `round_ended`    | `<winner:optional seat> <reason>`                 | `RoundEnded`    |

`reason` is `knockout`, `deadline` or `draw`.

The client tracks move points, slices used and whether the ability was used from these
events. When in doubt, the next `SNAPSHOT` is authoritative.

### 9.3 Options

After every `EVENTS` block that leaves a seat to act, the server sends that seat its
legal options. The client highlights exactly these and nothing else.

```
OPTIONS_BEGIN <v>
STEPS <list of hex>                    every legal step
SLICES <list of hex>                   the subset of STEPS that slices
PREVIEW <landing:hex> <wound> <slam> <fell:bool> <enemy_ends:hex>   one per SLICES hex
PHASES <list of hex>                   Winged Sandals destinations; `-` for other heroes
ABILITY <usable:bool> <list of hex>    legal ability targets
OPTIONS_END
```

`END_TURN` is always legal on your own turn, so it is not listed.

The other seat receives nothing extra. It knows from the last `turn_began` whose turn it is.

### 9.4 Actions

Sent by the active seat. `<v>` is the version of the last `OPTIONS` block the client
received. If the state has moved on since, the action is refused with `FAIL STALE`, so a
double click or a click that arrives late never applies to the wrong state.

| Client              | Meaning                                     |
| ------------------- | ------------------------------------------- |
| `STEP <v> <hex>`    | Step to an adjacent hex (and slice if able) |
| `PHASE <v> <hex>`   | Winged Sandals: pass through a boulder      |
| `ABILITY <v> <hex>` | Use the hero's active on the target         |
| `END_TURN <v>`      | End the turn                                |

Success reply: `OK`. The resulting `EVENTS` block is broadcast to both seats right after
the `OK`, followed by `OPTIONS` to whoever acts next.

`END_TURN` resolves the end of the turn, any collapse that is due, and the start of the
next turn, all in one `EVENTS` block.

Refusals (no strike): `FAIL STALE`, `FAIL NOT_YOUR_TURN`, `FAIL OFFER_PENDING`,
`FAIL ILLEGAL_STEP`, `FAIL ILLEGAL_PHASE`, `FAIL ABILITY_UNAVAILABLE`,
`FAIL ILLEGAL_TARGET`, `FAIL ROUND_OVER`.

## 10. Upgrade offers

Offers come from a shrine claim (mid-round, at the start of the claimant's turn) and from
the end of a round. An offer is sent **only to the seat it is for**.

```
S→seat:     OFFER <offer_id> <picks> <reason> <list of upgrade_id>
S→opponent: OPPONENT_CHOOSING
C:          TAKE <offer_id> <upgrade_id>
S:          OK
S→both:     UPGRADE_TAKEN <seat> <upgrade_id>
S→both:     SNAPSHOT block
```

- `reason` is `shrine`, `round_won` or `knocked_out`.
- `picks` is how many upgrades to take from this offer. Send one `TAKE` per pick. The
  offer closes after the last one.
- Refusals: `FAIL UNKNOWN_OFFER`, `FAIL NOT_OFFERED`.

**Shrine offers** pause the turn. The claimant gets no `OPTIONS` until the offer is
closed, and actions in the meantime fail with `OFFER_PENDING`.

**Round-end offers** go to both seats at once and are chosen in parallel. The next round
starts when both are closed.

## 11. Round and match end

After the `EVENTS` block with `round_ended`:

```
S→both: ROUND_RESULT <winner:optional seat> <reason> <wins_0> <wins_1>
```

Then, in order:

- **Draw:** no upgrades; the next `ROUND_START` follows (the round is replayed on a fresh map).
- **Match decided:** `MATCH_ENDED <champion:seat> <wins_0> <wins_1> <reason>`, with
  `reason` = `rounds`. No upgrade phase.
- **Otherwise:** the round-end `OFFER`s (§10), then `ROUND_START` once both are closed.

A forfeit (quit, leave, or grace period expiring) ends the match immediately from any
phase: `MATCH_ENDED <champion> <wins_0> <wins_1> forfeit`.

## 12. Error codes

`FAIL` (refused, no strike):

| Code                  | When                                                    |
| --------------------- | ------------------------------------------------------- |
| `VERSION_MISMATCH`    | `HELLO`/`RESUME` protocol version differs (then close)  |
| `DATA_MISMATCH`       | `HELLO`/`RESUME` data hash differs (then close)         |
| `BAD_NICK`            | Nickname does not match the allowed pattern             |
| `BAD_TOKEN`           | `RESUME` token unknown or expired                       |
| `NO_SUCH_ROOM`        | `JOIN` to a room that does not exist                    |
| `ROOM_FULL`           | `JOIN` to a room with two players                       |
| `LOCAL_ONLY`          | `LOCAL` on a public server, or lobby use on a local one |
| `HERO_UNAVAILABLE`    | `PICK` of a hero not in `PICK_TURN`                     |
| `NOT_YOUR_TURN`       | Seat-bound request from the seat not expected to act    |
| `STALE`               | Action quotes an old state version                      |
| `OFFER_PENDING`       | Action while a shrine offer is open                     |
| `ILLEGAL_STEP`        | `STEP` target not in `STEPS`                            |
| `ILLEGAL_PHASE`       | `PHASE` target not in `PHASES`                          |
| `ABILITY_UNAVAILABLE` | On cooldown, already used this turn, or not usable      |
| `ILLEGAL_TARGET`      | `ABILITY` target not legal                              |
| `ROUND_OVER`          | Action after `round_ended`                              |
| `UNKNOWN_OFFER`       | `TAKE` with an offer id not open for this seat          |
| `NOT_OFFERED`         | `TAKE` of an upgrade not in that offer                  |

`ERROR` (protocol violation, counts as a strike):

| Code              | When                                                                                |
| ----------------- | ----------------------------------------------------------------------------------- |
| `MALFORMED`       | Wrong field count, or a field that does not parse                                   |
| `UNKNOWN_COMMAND` | Command not defined in this document                                                |
| `BAD_STATE`       | Command not valid in the current state (e.g. `STEP` in the lobby, `JOIN` mid-match) |

`BYE <reason>` precedes every server-initiated close: `QUIT`, `PROTOCOL` (3 strikes),
`TIMEOUT` (no handshake or heartbeat), `REPLACED` (§4.3), `SHUTDOWN`.

## 13. Data hash

Both sides load the same files from `shared/data` and must agree on them. The data hash is
**FNV-1a 64-bit** over the raw bytes of these files, in this order, with nothing between
them:

```
heroes.xml, abilities.xml, upgrades.xml, rules.xml
```

sent as 16 lower-case hex digits. `.gitattributes` in `agon-shared` must pin these files
to `eol=lf`, or a Windows checkout produces a different hash.

## 14. Example

A turn in an online match: Achilles (seat 0) at `0,1`, the enemy adjacent at `1,0`.
The client of seat 0 is shown; `→1` marks lines only seat 1 sees.

```
S: EVENTS_BEGIN 41
S: EV parity 0 1
S: EV turn_began 0 5 3
S: EVENTS_END
S: OPTIONS_BEGIN 41
S: STEPS 1,1;-1,1;-1,2;0,2
S: SLICES 1,1
S: PREVIEW 1,1 1 0 0 1,-1
S: PHASES -
S: ABILITY 1 0,1;-1,1;-2,1;-1,2;-2,3
S: OPTIONS_END
C: STEP 41 1,1
S: OK
S: EVENTS_BEGIN 42
S: EV stepped 0 0,1 1,1 1
S: EV sliced 0 1 1
S: EV pushed 1 1,0 1,-1 1
S: EV damaged 1 1 0 1 9
S: EVENTS_END
S: OPTIONS_BEGIN 42
…
S: OPTIONS_END
C: STEP 41 2,1
S: FAIL STALE
C: END_TURN 42
S: OK
S: EVENTS_BEGIN 43
S: EV turn_ended 0 5
S: EV turn_began 1 6 3
S: EVENTS_END
→1 S: OPTIONS_BEGIN 43
→1 …
```

## 15. Open questions

- **Mirror matches.** Can both players pick the same hero? This document assumes not:
  the second `PICK_TURN` leaves out the first pick.
- **Turn timer.** The GDD has none. Without one, a player can stall a match forever while
  staying connected. A per-turn limit with auto `END_TURN` would fix it.
- **Who is seat 0.** Currently the room creator, who therefore always picks first. A coin
  flip at hero select would be fairer.
- **Spectators and replays.** Not covered. The event stream is enough to support both later.
