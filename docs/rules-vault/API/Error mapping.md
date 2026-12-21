---
tags:
  - rules/api
  - rules/guide
---

# Error mapping

[[Error]] → protocol reply (§12.3). `FAIL` is a legitimate refusal, `ERROR` counts as a
strike (3 strikes → `BYE PROTOCOL`).

| `Error` | Reply | Typical cause |
|---|---|---|
| `None` | `OK` | — |
| `WrongPhase` | `ERROR BAD_STATE` | `PICK` during a round, `STEP` during hero select, `TAKE` in hero select, `forfeit` after the end |
| `NotYourTurn` | `ERROR NOT_YOUR_TURN` | action / `PICK` from the other seat, seat outside 0/1 |
| `RoundOver` | `ERROR ROUND_OVER` | action after `round_ended` (normally unreachable: the next round starts in the same call) |
| `HeroUnavailable` | `ERROR HERO_UNAVAILABLE` | hero not in `PICK_TURN` list (taken by the other seat, or not playable) |
| `OfferPending` | `ERROR OFFER_PENDING` | turn action while the seat's shrine offer is open |
| `UnknownOffer` | `ERROR UNKNOWN_OFFER` | `TAKE` on an offer this seat never owned |
| `OfferClosed` | **`FAIL OFFER_CLOSED`** | `TAKE` on this seat's offer that is already full (double click) — no strike |
| `NotOffered` | `ERROR NOT_OFFERED` | upgrade not among the choices, or already taken from this offer |
| `IllegalStep` | `ERROR ILLEGAL_STEP` | target not in OPTIONS `STEPS` |
| `IllegalPhase` | `ERROR ILLEGAL_PHASE` | target not in `PHASES` |
| `AbilityUnavailable` | `ERROR ABILITY_UNAVAILABLE` | cooldown, used this turn, or preconditions (e.g. throw without adjacency) |
| `IllegalTarget` | `ERROR ILLEGAL_TARGET` | target not in `ABILITY` targets |

```cpp
std::string toReply(R::Error e) {
  switch (e) {
  case R::Error::None:               return "OK";
  case R::Error::OfferClosed:        return "FAIL OFFER_CLOSED";
  case R::Error::WrongPhase:         return "ERROR BAD_STATE";
  case R::Error::NotYourTurn:        return "ERROR NOT_YOUR_TURN";
  case R::Error::RoundOver:          return "ERROR ROUND_OVER";
  case R::Error::HeroUnavailable:    return "ERROR HERO_UNAVAILABLE";
  case R::Error::OfferPending:       return "ERROR OFFER_PENDING";
  case R::Error::UnknownOffer:       return "ERROR UNKNOWN_OFFER";
  case R::Error::NotOffered:         return "ERROR NOT_OFFERED";
  case R::Error::IllegalStep:        return "ERROR ILLEGAL_STEP";
  case R::Error::IllegalPhase:       return "ERROR ILLEGAL_PHASE";
  case R::Error::AbilityUnavailable: return "ERROR ABILITY_UNAVAILABLE";
  case R::Error::IllegalTarget:      return "ERROR ILLEGAL_TARGET";
  }
  return "ERROR BAD_STATE";   // value outside the enum
}
```

Codes the rules never produce (network layer only): `UNKNOWN_COMMAND`, `MALFORMED`,
`INVALID_VALUE`, `BAD_STATE` for lobby commands, `FAIL STALE`, `FAIL PAUSED`.

**Check order** for turn actions (protocol §9.4): `PAUSED` → `STALE` → then
[[Match.apply]], which checks phase → turn → offer → round over → legality in that order
([[Match.act]]).
