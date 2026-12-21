#pragma once

#include "rules/Board.hpp"
#include "rules/RulesConfig.hpp"

#include <cstdint>
#include <set>

/// §5. Terrain is generated for one half only and then rotated onto the other,
/// so the board is symmetric by construction instead of by checking.
namespace Game::Rules::MapGenerator {

struct Result {
  Board board;
  std::uint64_t seed; // the seed that produced the board
  int attempts;
  bool usedFallback;
};

/// A validated, half-turn symmetric board. Retries with seed + 1 when a board
/// is rejected, and falls back to a stock board after maxAttempts (§5.6).
Result generate(std::uint64_t seed, const RulesConfig &rules = RulesConfig{});

/// One generation pass without validation. Public so tests can measure how
/// often boards are rejected.
Board attempt(std::uint64_t seed, const RulesConfig &rules);

/// The four checks of §5.4
bool validate(const Board &board);

/// Passable hexes reachable from `from` by walking
std::set<Hex> floodFill(const Board &board, Hex from);

/// The hand-made board of §5.6. Sparse on purpose: a boring board that always
/// validates is the point.
Board fallback(const RulesConfig &rules = RulesConfig{});

} // namespace Game::Rules::MapGenerator
