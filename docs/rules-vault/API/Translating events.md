---
tags:
  - rules/api
  - rules/guide
---

# Translating events

One [[Result]] can span several protocol messages. Walk `events` in order, collecting
**round** events into an EVENTS block, and **flush the block before every match event**,
which becomes its own message ([[Events]] has the full table).

```cpp
void Room::broadcast(const std::vector<R::Event> &events) {
  std::vector<std::string> block;
  auto flush = [&] {
    if (block.empty()) return;
    sendBoth("EVENTS_BEGIN " + std::to_string(version));
    for (auto &l : block) sendBoth(l);
    sendBoth("EVENTS_END");
    block.clear();
  };
  for (const R::Event &e : events) {
    std::visit([&](const auto &ev) {
      using T = std::decay_t<decltype(ev)>;
      if constexpr (std::is_same_v<T, R::Stepped>)
        block.push_back("EV stepped " + seat(ev.hero) + " " + ev.from.toString() + " " +
                        ev.to.toString() + " " + std::to_string(ev.cost));
      // … one branch per round event …
      else if constexpr (std::is_same_v<T, R::RoundEnded>) {
        block.push_back("EV round_ended " + optSeat(ev.winner) + " " + reason(ev.reason));
        flush();
        sendBoth(roundResult(ev));                // uses match.state()->roundsWon()
      }
      else if constexpr (std::is_same_v<T, R::HeroPicked>)   { flush(); sendBoth(heroPicked(ev)); }
      else if constexpr (std::is_same_v<T, R::RoundStarted>) { flush(); sendBoth(roundStart(ev)); sendSnapshot(); }
      else if constexpr (std::is_same_v<T, R::OfferOpened>)  { flush(); sendOffer(ev); }   // owner: OFFER, other: OPPONENT_CHOOSING
      else if constexpr (std::is_same_v<T, R::UpgradeTaken>) { flush(); sendBoth(taken(ev)); sendSnapshot(); }
      else if constexpr (std::is_same_v<T, R::MatchEnded>)   { flush(); sendBoth(matchEnded(ev)); }
    }, e);
  }
  flush();
}
```

## Typical sequences

| Request | `events` | Messages |
|---|---|---|
| second `PICK` | HeroPicked, RoundStarted, (ParityFlipped), TurnBegan | `HERO_PICKED`, `ROUND_START`, SNAPSHOT, EVENTS{turn_began} |
| `STEP` | Stepped [, Sliced, Pushed/Slammed/Fell, Damaged] | EVENTS |
| killing slice | …, Damaged, RoundEnded, OfferOpened ×2 | EVENTS{…round_ended}, `ROUND_RESULT`, `OFFER`/`OPPONENT_CHOOSING` ×2 |
| match-winning slice | …, RoundEnded, MatchEnded | EVENTS, `ROUND_RESULT`, `MATCH_ENDED` |
| `END_TURN` | TurnEnded, [RingCollapsed, Fell, Damaged], (ParityFlipped), TurnBegan, [ShrineClaimed, OfferOpened] | EVENTS, maybe `OFFER` |
| `END_TURN` on the deadline | TurnEnded, …, RoundEnded, … | EVENTS, `ROUND_RESULT`, … |
| draw | …, RoundEnded{-, Draw}, RoundStarted, TurnBegan | EVENTS, `ROUND_RESULT`, `ROUND_START`, SNAPSHOT, EVENTS |
| last `TAKE` between rounds | UpgradeTaken, RoundStarted, TurnBegan | `UPGRADE_TAKEN`, SNAPSHOT, `ROUND_START`, SNAPSHOT, EVENTS |

## Snapshot timing

`apply` returns after the **whole** action, so a SNAPSHOT built while translating
(after `RoundStarted`) already reflects the events that follow it (e.g. the first
`TurnBegan`). That is safe because those events carry absolute values (turn, MP,
health, positions), and the protocol says the latest SNAPSHOT wins. The client should
apply events as "set to", not "add".

## Visibility

`OfferOpened.choices` go **only** to `OfferOpened.player`. Everything else is public.
