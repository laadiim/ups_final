---
tags:
  - rules/struct
---

# Marker

```cpp
struct Marker { Hex where; std::string kind; int owner; };
```
> `Game::Rules::Marker` · `server/src/rules/RoundState.hpp`

Snares (`snare`) and threads (`thread`). They never block movement, sight or pushes
(§4.5). SNAPSHOT `MARKER <hex> <kind> <owner>` lines come from [[RoundState.markers]].
No implemented ability creates one yet (Atalanta and Theseus are not playable).
