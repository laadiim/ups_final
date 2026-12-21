#include "Random.hpp"

namespace Game::Rules {

std::uint64_t Random::nextU64() {
  // splitmix64: step the state by a fixed odd constant, then scramble it
  state_ += 0x9E3779B97F4A7C15ULL;
  std::uint64_t z = state_;
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
  return z ^ (z >> 31);
}

std::uint64_t Random::bounded(std::uint64_t n) {
  // The lowest 2^64 mod n values would make small results slightly more likely,
  // so they are rejected and drawn again
  const std::uint64_t threshold = (0 - n) % n;
  for (;;) {
    const std::uint64_t x = nextU64();
    if (x >= threshold)
      return x % n;
  }
}

int Random::next(int maxExclusive) {
  if (maxExclusive <= 0)
    return 0;
  return static_cast<int>(bounded(static_cast<std::uint64_t>(maxExclusive)));
}

int Random::next(int minInclusive, int maxExclusive) {
  if (maxExclusive <= minInclusive)
    return minInclusive;
  // Widened first, so a range wider than INT_MAX does not overflow
  const auto span = static_cast<std::uint64_t>(
      static_cast<std::int64_t>(maxExclusive) - minInclusive);
  return static_cast<int>(minInclusive + static_cast<std::int64_t>(bounded(span)));
}

std::uint64_t mixSeed(std::initializer_list<std::uint64_t> values) {
  std::uint64_t h = 17;
  for (std::uint64_t v : values)
    h = h * 31 + v; // unsigned, so wrapping around is well defined
  return h;
}

} // namespace Game::Rules
