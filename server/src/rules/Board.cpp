#include "Board.hpp"

#include <algorithm>
#include <stdexcept>
#include <tuple>

namespace Game::Rules {

// Terrain is stored in a plain vector in the canonical order of range() instead
// of the C# Dictionary<Hex, Terrain>. The order is the same one the C# dictionary
// keeps (hexes are inserted in Range order and never removed), it is the order of
// the terrain string in the protocol, and copying the board is a vector copy.
Board::Board(const RulesConfig &rules)
    : rules_(rules), survivingRadius_(rules.boardRadius),
      hexes_(range(rules.boardRadius)), cells_(hexes_.size(), Terrain::Open) {
  // hexes_ is sorted by q, so a column starts wherever q changes
  const int n = radius();
  columnStart_.assign(2 * n + 1, 0);
  for (std::size_t i = 0; i < hexes_.size(); ++i)
    if (i == 0 || hexes_[i].q != hexes_[i - 1].q)
      columnStart_[hexes_[i].q + n] = static_cast<int>(i);

  set(Hex{}, Terrain::Omphalos);
}

std::optional<std::size_t> Board::index(Hex h) const {
  const int n = radius();
  // q and r are checked first and without abs(), so huge coordinates from a
  // client cannot overflow. After that s = -q - r is safe to compute.
  if (h.q < -n || h.q > n || h.r < -n || h.r > n)
    return std::nullopt;
  if (h.s() < -n || h.s() > n)
    return std::nullopt;

  // Within its column, r runs upwards from rMin (same bounds as range())
  const int rMin = std::max(-n, -h.q - n);
  return static_cast<std::size_t>(columnStart_[h.q + n] + (h.r - rMin));
}

Terrain Board::at(Hex h) const {
  const auto i = index(h);
  if (!i)
    throw std::out_of_range("Board::at: " + h.toString() + " is off the board");
  return cells_[*i];
}

void Board::set(Hex h, Terrain t) {
  const auto i = index(h);
  if (!i)
    throw std::out_of_range("Board::set: " + h.toString() + " is off the board");
  cells_[*i] = t;
}

Terrain Board::terrainAt(Hex h) const {
  const auto i = index(h);
  return i ? cells_[*i] : Terrain::Chasm;
}

// Off the board counts as chasm, which cannot be entered and does not block
// sight, so these three give the same answers off the board as the C# code.
// The free functions need `Rules::`, an unqualified name would find the member.
bool Board::isPassable(Hex h) const { return Rules::isPassable(terrainAt(h)); }

bool Board::blocksSight(Hex h) const { return Rules::blocksSight(terrainAt(h)); }

int Board::moveCost(Hex h) const { return Rules::moveCost(terrainAt(h), rules_); }

// Unlike the three above, off the board is not chasm here: a push into a chasm
// carries on, a push off the edge stops
bool Board::stopsPush(Hex h) const {
  const auto i = index(h);
  return !i || Rules::blocksPush(cells_[*i]);
}

std::vector<Hex> Board::shrineHexes() const {
  std::vector<Hex> result;
  for (std::size_t i = 0; i < hexes_.size(); ++i)
    if (cells_[i] == Terrain::Shrine)
      result.push_back(hexes_[i]);
  return result;
}

int Board::blockingNeighbours(Hex h) const {
  const auto around = h.neighbours();
  return static_cast<int>(std::count_if(
      around.begin(), around.end(), [this](Hex n) { return stopsPush(n); }));
}

std::vector<Hex> Board::nextRingToFall() const {
  if (survivingRadius_ <= 1)
    return {};
  return ring(survivingRadius_);
}

std::vector<Hex> Board::collapseOutermostRing() {
  // The innermost ring never falls (§8)
  if (survivingRadius_ <= 1)
    return {};

  // In ring() order, which is also the order of the ring_collapsed event
  std::vector<Hex> lost;
  for (Hex h : ring(survivingRadius_))
    if (contains(h)) {
      set(h, Terrain::Chasm);
      lost.push_back(h);
    }
  --survivingRadius_;
  return lost;
}

std::optional<Hex> Board::nearestFreeHex(Hex from,
                                         const std::vector<Hex> &occupied) const {
  // Nearest first, then towards the centre. The GDD lets the falling player
  // choose among equal hexes; until the client offers that choice, q and r
  // decide, so the result is reproducible. Same order as the C# version.
  const auto key = [from](Hex h) {
    return std::tuple{distance(from, h), h.length(), h.q, h.r};
  };

  std::optional<Hex> best;
  for (std::size_t i = 0; i < hexes_.size(); ++i) {
    const Hex h = hexes_[i];
    if (!Rules::isPassable(cells_[i]))
      continue;
    if (std::find(occupied.begin(), occupied.end(), h) != occupied.end())
      continue;
    if (!best || key(h) < key(*best))
      best = h;
  }
  return best;
}

} // namespace Game::Rules
