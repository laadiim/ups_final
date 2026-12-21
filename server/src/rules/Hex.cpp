#include "Hex.hpp"

#include <algorithm>
#include <stdexcept>

namespace Game::Rules {

namespace {

// floor(a / b) for b > 0. Built-in division rounds towards zero instead.
int floorDiv(int a, int b) { return a / b - (a % b != 0 && a < 0); }

// ceil(a / b) for b > 0.
int ceilDiv(int a, int b) { return a / b + (a % b != 0 && a > 0); }

// The line code below works with exact fractions x / n moved by a tiny nudge
// c * eps, where eps is smaller than any 1/n step. It is the integer version of
// the C# Hex.Line, which adds 1e-6 to doubles to the same effect.

// Rounds x / n + c * eps to the nearest integer. The nudge only matters when x
// / n lies exactly halfway between two integers: it then decides the direction.
int roundNudged(int x, int n, int c) {
  return c > 0 ? floorDiv(2 * x + n, 2 * n) // halfway rounds up
               : ceilDiv(2 * x - n, 2 * n); // halfway rounds down
}

// How far a coordinate moved when rounded: the exact part in units of 1/n, then
// the multiple of eps. Compared in that order, so eps only breaks exact ties.
struct RoundingError {
  int exact;
  int nudge;
  auto operator<=>(const RoundingError &) const = default;
};

// |rounded - (x / n + c * eps)|
RoundingError roundingError(int rounded, int x, int n, int c) {
  const int diff = rounded * n - x;
  if (diff > 0)
    return {diff, -c};
  if (diff < 0)
    return {-diff, c};
  return {0, std::abs(c)};
}

// The point i/n of the way from a to b, rounded to the hex that contains it
Hex lerpRound(Hex a, Hex b, int i, int n, int sign) {
  // Exact point a + (b - a) * i / n, kept multiplied by n so it stays integral.
  // The nudge moves q and r by sign * eps, so s = -q - r moves by -2 * sign *
  // eps.
  const int q = a.q * n + (b.q - a.q) * i;
  const int r = a.r * n + (b.r - a.r) * i;
  const int s = -q - r;

  int rq = roundNudged(q, n, sign);
  int rr = roundNudged(r, n, sign);
  const int rs = roundNudged(s, n, -2 * sign);

  // Rounding each coordinate on its own can break q + r + s = 0. Like the C#
  // code, recompute the coordinate that moved the most from the other two (if
  // it is s, nothing to do, it is not stored).
  const RoundingError eq = roundingError(rq, q, n, sign);
  const RoundingError er = roundingError(rr, r, n, sign);
  const RoundingError es = roundingError(rs, s, n, -2 * sign);
  if (eq > er && eq > es)
    rq = -rr - rs;
  else if (er > es)
    rr = -rq - rs;
  return {rq, rr};
}

} // namespace

// Neigbour in given direction (0-5, see kDirections). Throws std::out_of_range
// for invalid index
Hex Hex::neighbour(int direction) const {
  return *this + kDirections.at(direction);
}

std::array<Hex, 6> Hex::neighbours() const {
  std::array<Hex, 6> result;
  for (std::size_t d = 0; d < kDirections.size(); ++d)
    result[d] = *this + kDirections[d];
  return result;
}

// Format `hex` as defined in protocol, i.e. `-4,4`
std::string Hex::toString() const {
  return std::to_string(q) + "," + std::to_string(r);
}

// Distance between two hexes
int distance(Hex a, Hex b) { return (a - b).length(); }

// Check if hexes are adjacent, distance(a, b) returns 1
bool adjacent(Hex a, Hex b) { return distance(a, b) == 1; }

// Only called by the rules with hexes they already know are adjacent, so the
// exception means a bug in the rules, not bad input from a client
Hex unitStep(Hex from, Hex to) {
  if (!adjacent(from, to))
    throw std::invalid_argument("unitStep: " + from.toString() + " -> " +
                                to.toString() + " are not adjacent");
  return to - from;
}

// Walk the segment in distance(a, b) equal steps and round each point to a hex.
// Without the nudge, a line running exactly along a border would sit halfway
// between two hexes and either could be picked. The nudge picks one side
// consistently. Line of sight traces both sides to see both bordering hexes.
std::vector<Hex> line(Hex a, Hex b, Nudge nudge) {
  const int n = distance(a, b);
  if (n == 0)
    return {a};

  const int sign = nudge == Nudge::Plus ? 1 : -1;
  std::vector<Hex> result;
  result.reserve(n + 1);
  for (int i = 0; i <= n; ++i)
    result.push_back(lerpRound(a, b, i, n, sign));
  return result;
}

Hex pushDirection(Hex source, Hex target) {
  if (source == target)
    throw std::invalid_argument("pushDirection: source and target are both " +
                                source.toString());
  // The line has at least two hexes here, and consecutive ones are adjacent
  const std::vector<Hex> path = line(source, target);
  return unitStep(path[path.size() - 2], path.back());
}

// Returns a hollow ring with given radius
std::vector<Hex> ring(int radius) {
  if (radius < 0)
    return {};
  if (radius == 0)
    return {Hex{}};

  std::vector<Hex> result;
  result.reserve(6 * radius);

  // Start in the corner of the ring in direction SW (hex -radius,radius),
  // Do radius steps, switch to next direction in kDirections, repeat 6 times,
  // Each corner only added as first hex in new side.
  Hex h = kDirections[4] * radius;
  for (int d = 0; d < 6; ++d)
    for (int i = 0; i < radius; ++i) {
      result.push_back(h);
      h = h + kDirections[d];
    }
  return result;
}

// Every hex with distance from center less than or equal to radius
std::vector<Hex> range(int radius) {
  std::vector<Hex> result;
  for (int q = -radius; q <= radius; ++q) {
    int rMin = std::max(-radius, -q - radius);
    int rMax = std::min(radius, -q + radius);
    for (int r = rMin; r <= rMax; ++r)
      result.push_back({q, r});
  }
  return result;
}

} // namespace Game::Rules
