---
tags:
  - rules/api
  - rules/enum
---

# RoundEndReason

```cpp
enum class RoundEndReason : std::uint8_t { Knockout, Deadline, Draw };
```
> `Game::Rules::RoundEndReason` · `server/src/rules/Event.hpp`

Why a round ended. Protocol `knockout` / `deadline` / `draw`. In [[RoundEnded]] and [[RoundState.endReason]].
