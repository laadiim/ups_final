#pragma once

#include <cstdint>
#include <initializer_list>

namespace Game::Rules {

/// Small deterministic random number generator (splitmix64), used in place of
/// the C# System.Random. Only the server rolls, so it does not have to match any
/// other implementation, only give the same sequence for the same seed anywhere.
class Random {
public:
  explicit Random(std::uint64_t seed) : state_(seed) {}

  std::uint64_t nextU64();

  /// Uniform integer in [0, maxExclusive). Returns 0 if maxExclusive <= 0.
  int next(int maxExclusive);

  /// Uniform integer in [minInclusive, maxExclusive). Returns minInclusive if
  /// the range is empty.
  int next(int minInclusive, int maxExclusive);

private:
  /// Uniform integer in [0, n) for n > 0, without modulo bias
  std::uint64_t bounded(std::uint64_t n);

  std::uint64_t state_;
};

/// Combines numbers into one seed, the same way in every process (C# MatchState.Mix)
std::uint64_t mixSeed(std::initializer_list<std::uint64_t> values);

} // namespace Game::Rules
