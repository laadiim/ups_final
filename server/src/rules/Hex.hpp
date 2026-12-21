#pragma once

#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

namespace Game::Rules {

/// Axial coordinates (q, r); third cubic coordinate s = -q - r is implied
struct Hex {
  int q = 0;
  int r = 0;

  constexpr int s() const { return -q - r; }

  constexpr Hex operator+(Hex o) const { return {q + o.q, r + o.r}; }
  constexpr Hex operator-(Hex o) const { return {q - o.q, r - o.r}; }
  constexpr Hex operator*(int k) const { return {q * k, r * k}; }
  constexpr auto operator<=>(const Hex &) const = default;

  /// Distance from the middle: (|q| + |q+r| + |r|) / 2.
  int length() const {
    return (std::abs(q) + std::abs(q + r) + std::abs(r)) / 2;
  }

  Hex neighbour(int direction) const;

  /// All six neighbours, in the order of kDirections
  std::array<Hex, 6> neighbours() const;

  /// Hex belongs to the half of the first player: (r, q) > (0, 0)
  constexpr bool isFirstPlayerHalf() const {
    return r > 0 || (r == 0 && q > 0);
  }

  /// Mirror through the map centre - map symetry
  constexpr Hex mirror() const { return {-q, -r}; }

  /// q,r as defined by the protocol
  std::string toString() const;
};

/// E, NE, NW, W, SW, SE - order from the protocol
inline constexpr std::array<Hex, 6> kDirections{{
    {+1, 0},
    {+1, -1},
    {0, -1},
    {-1, 0},
    {-1, +1},
    {0, +1},
}};

int distance(Hex a, Hex b);
bool adjacent(Hex a, Hex b);

/// Step from a hex to an adjacent one, i.e. one of kDirections.
/// Throws std::invalid_argument if the hexes are not adjacent.
Hex unitStep(Hex from, Hex to);

/// Which side a straight line is moved to when it runs exactly along the border
/// between two hexes. Plus is used for lines and pushes, line of sight checks
/// both.
enum class Nudge { Plus, Minus };

/// Hexes on the straight segment between the centres of a and b, both ends
/// included: distance(a, b) + 1 hexes, each adjacent to the previous one.
std::vector<Hex> line(Hex a, Hex b, Nudge nudge = Nudge::Plus);

/// Direction of a push delivered along the line from source to target: the last
/// step of that line (GDD §6, R4).
/// Throws std::invalid_argument if source == target.
Hex pushDirection(Hex source, Hex target);

/// 6 * n hexes with distance = radius from the centre
std::vector<Hex> ring(int radius);

/// All hexes with max(|q|, |r|, |s|) <= radius
std::vector<Hex> range(int radius);

} // namespace Game::Rules

/// Lets Hex be a key in std::unordered_map and std::unordered_set
template <> struct std::hash<Game::Rules::Hex> {
  std::size_t operator()(Game::Rules::Hex h) const noexcept {
    // Both coordinates packed into one 64-bit number, so no two hexes collide
    const std::uint64_t packed =
        (std::uint64_t(std::uint32_t(h.q)) << 32) | std::uint32_t(h.r);
    return std::hash<std::uint64_t>{}(packed);
  }
};
