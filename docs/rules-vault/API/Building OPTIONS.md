---
tags:
  - rules/api
  - rules/guide
---

# Building OPTIONS

```cpp
void Room::sendOptions(int seat, const R::Options &o) {
  send(seat, "OPTIONS_BEGIN " + std::to_string(version));
  send(seat, "STEPS "  + hexList(o.steps));
  std::vector<R::Hex> sliceHexes;
  for (auto &p : o.slices) sliceHexes.push_back(p.at);
  send(seat, "SLICES " + hexList(sliceHexes));
  for (auto &p : o.slices)
    send(seat, "PREVIEW " + p.at.toString() + " " + std::to_string(p.wound) + " " +
               std::to_string(p.slam) + " " + (p.fell ? "1" : "0") + " " + p.enemyEnds.toString());
  send(seat, "PHASES " + hexList(o.phases));
  send(seat, std::string("ABILITY ") + (o.abilityUsable ? "1" : "0") + " " + hexList(o.abilityTargets));
  send(seat, "OPTIONS_END");
}
// hexList: items joined by ';', "-" when empty (protocol §2)
```

When to send: after every successful action/take, to [[Match.seatToAct]], only when the
phase is `Playing` and that seat has no open offer. [[Match.options]] returns an empty
`Options` for anyone else — do not send an empty block to the waiting player.

Source of each field: [[Options]], [[SlicePreview]].
