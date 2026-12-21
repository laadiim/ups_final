#include "LineOfSight.hpp"

namespace Game::Rules::LineOfSight {

namespace {

bool isTraceBlocked(const Board &board, Hex from, Hex to, Nudge nudge) {
  const std::vector<Hex> path = line(from, to, nudge);
  // The end points themselves never block
  for (std::size_t i = 1; i + 1 < path.size(); ++i)
    if (board.blocksSight(path[i]))
      return true;
  return false;
}

} // namespace

bool isClear(const Board &board, Hex from, Hex to) {
  if (from == to)
    return true;
  // Two traces nudged to opposite sides. On a normal line both pass through the
  // same hexes, so "both blocked" is just "blocked". On a line along a border
  // they pass through the two bordering hexes, which is what R11 asks for.
  return !(isTraceBlocked(board, from, to, Nudge::Plus) &&
           isTraceBlocked(board, from, to, Nudge::Minus));
}

std::vector<Hex> rayCast(const Board &board, Hex origin, Hex direction, int range) {
  std::vector<Hex> path;
  Hex cur = origin;
  for (int i = 0; i < range; ++i) {
    cur = cur + direction;
    if (!board.contains(cur))
      break;
    path.push_back(cur);
    if (board.blocksSight(cur))
      break;
  }
  return path;
}

} // namespace Game::Rules::LineOfSight
