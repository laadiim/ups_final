#pragma once

#include "rules/RulesConfig.hpp"

#include <cstdint>
#include <limits>

namespace Game::Rules {

/// The six terrain types (GDD §4.4)
enum class Terrain : std::uint8_t {
  Open,
  Scree,
  Boulder,
  Chasm,
  Shrine,
  Omphalos,
};

/// moveCost of terrain a hero cannot enter. Never add anything to it, the sum
/// overflows (undefined behaviour in C++): check isPassable first.
inline constexpr int kImpassableCost = std::numeric_limits<int>::max();

/// A hero may walk onto it. A chasm cannot be walked onto, but a push still
/// enters it (R8), so isPassable and blocksPush are different questions.
constexpr bool isPassable(Terrain t) {
  return t == Terrain::Open || t == Terrain::Scree || t == Terrain::Shrine;
}

/// Stops a push, the rest of the push turns into slam damage (R6)
constexpr bool blocksPush(Terrain t) {
  return t == Terrain::Boulder || t == Terrain::Omphalos;
}

/// Blocks line of sight (R11). Chasm, scree and shrine do not.
constexpr bool blocksSight(Terrain t) {
  return t == Terrain::Boulder || t == Terrain::Omphalos;
}

/// Move points to step onto this terrain, kImpassableCost if a hero cannot
constexpr int moveCost(Terrain t, const RulesConfig &rules) {
  // Every value listed and no default, so the compiler warns (-Wswitch) when a
  // new terrain is added and not handled here
  switch (t) {
  case Terrain::Open:
  case Terrain::Shrine:
    return 1;
  case Terrain::Scree:
    return rules.screeCost;
  case Terrain::Boulder:
  case Terrain::Chasm:
  case Terrain::Omphalos:
    return kImpassableCost;
  }
  return kImpassableCost; // a value outside the enum
}

} // namespace Game::Rules
