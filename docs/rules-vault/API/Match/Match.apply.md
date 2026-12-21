---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "public method"
header: "server/src/rules/Match.hpp"
---

# `Match::apply`

> Part of [[Match]] · public method · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
Result apply(int seat, const Action &action);
```

Dispatch:
- [[Pick]] → [[Match.pick]]
- [[Take]] → [[Match.take]]
- [[Step]], [[Phase]], [[UseAbility]], [[EndTurn]] → [[Match.act]]

A refused action has `events` empty. A successful one may contain several logical
stages: an `EndTurn` can end the turn, collapse a ring, end the round, open the
round-end offers or start the next round and begin its first turn — all in one
[[Result]]. See [[Translating events]].

## Parameters
| Name | Meaning |
|---|---|
| `seat` | 0 or 1; anything else → `NotYourTurn` |
| `action` | [[Action]] |

## Returns
[[Result]]: `error` ([[Error]]) and `events` ([[Events]]).

## Throws
Never (for any seat / action value).

## See also
- [[Match]]
- [[Error mapping]]
