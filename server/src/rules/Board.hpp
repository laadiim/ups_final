#pragma once

#include "rules/Hex.hpp"
#include "rules/RulesConfig.hpp"
#include "rules/Terrain.hpp"

#include <cstddef>
#include <optional>
#include <vector>

namespace Game::Rules {

/// The hexfield: 61 hexes for a radius-4 board in axial coordinates, with the
/// Omphalos at the origin (GDD §4.1). Also owns the collapsing shore (§8),
/// because which ring is still standing is a property of the board.
///
/// Copying a Board makes an independent copy (C# Board.Clone).
class Board {
public:
  /// Open board with the Omphalos in the middle
  explicit Board(const RulesConfig &rules = RulesConfig{});

  const RulesConfig &rules() const { return rules_; }

  /// The full radius. Hexes outside it do not exist.
  int radius() const { return rules_.boardRadius; }

  /// The outermost ring that has not fallen into the sea yet. Fallen rings stay
  /// on the board as chasm, so the geometry never changes, only what is walkable.
  int survivingRadius() const { return survivingRadius_; }

  /// Every hex of the board, in the order of the terrain string (protocol §2)
  const std::vector<Hex> &hexes() const { return hexes_; }

  std::size_t count() const { return hexes_.size(); }

  /// Safe for any coordinates, so it can be the first check of a hex that came
  /// from the network
  bool contains(Hex h) const { return index(h).has_value(); }

  /// Terrain of a hex on the board.
  /// Throws std::out_of_range for a hex off the board.
  Terrain at(Hex h) const;

  /// Changes the terrain of a hex on the board (map generation, tests).
  /// Throws std::out_of_range for a hex off the board.
  void set(Hex h, Terrain t);

  /// Terrain of any hex, off the board counts as chasm
  Terrain terrainAt(Hex h) const;

  /// A hero may stand here
  bool isPassable(Hex h) const;

  /// A push travelling into this hex stops (R6): boulders, the Omphalos and the
  /// edge of the board. Chasms do not stop a push, the victim falls in (R8).
  bool stopsPush(Hex h) const;

  /// Blocks line of sight (R11)
  bool blocksSight(Hex h) const;

  /// Move points to step onto the hex, kImpassableCost if a hero cannot
  int moveCost(Hex h) const;

  std::vector<Hex> shrineHexes() const;

  /// Neighbours of a hex that stop a push, the GDD's "exits" count (§9.4)
  int blockingNeighbours(Hex h) const;

  /// The ring due to fall next, shown a full turn in advance (§14). Empty once
  /// only the innermost ring is left.
  std::vector<Hex> nextRingToFall() const;

  /// The outermost surviving ring falls into the sea and becomes chasm (§8).
  /// Returns the lost hexes, so the caller can remove heroes and markers on them.
  std::vector<Hex> collapseOutermostRing();

  /// The nearest passable hex that is not in `occupied`, where a hero who fell
  /// into a chasm lands (R8). Empty if there is no such hex.
  std::optional<Hex> nearestFreeHex(Hex from,
                                    const std::vector<Hex> &occupied = {}) const;

private:
  /// Position of the hex in hexes_ and cells_, empty if it is off the board
  std::optional<std::size_t> index(Hex h) const;

  RulesConfig rules_;
  int survivingRadius_;
  std::vector<Hex> hexes_;       // range(radius), sorted by q, then r
  std::vector<Terrain> cells_;   // cells_[i] is the terrain of hexes_[i]
  std::vector<int> columnStart_; // index of the first hex of each column q
};

} // namespace Game::Rules
