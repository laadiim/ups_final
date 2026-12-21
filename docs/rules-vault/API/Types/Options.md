---
tags:
  - rules/api
  - rules/struct
---

# Options

```cpp
struct Options {
  std::vector<Hex> steps;
  std::vector<SlicePreview> slices; // a subset of steps
  std::vector<Hex> phases;
  bool abilityUsable = false;
  std::vector<Hex> abilityTargets;
};
```
> `Game::Rules::Options` · `server/src/rules/Match.hpp`

The legal moves of the seat to act, from [[Match.options]]. Maps 1:1 onto the OPTIONS
block — see [[Building OPTIONS]]. `END_TURN` is always legal on your own turn and is not
listed. The thin client highlights exactly these and nothing else.
