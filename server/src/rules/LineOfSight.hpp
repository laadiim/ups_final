#pragma once

#include "rules/Board.hpp"
#include "rules/Hex.hpp"

#include <vector>

namespace Game::Rules::LineOfSight {

/// R11. Draw the straight segment between two hex centres; sight is blocked if
/// it passes through a boulder or the Omphalos. If it runs exactly along the
/// border between two hexes, it is blocked only when both of them block.
bool isClear(const Board &board, Hex from, Hex to);

/// The hexes a straight shot passes through, in order, starting one hex out
/// from `origin` and stopping at the first hex that blocks sight or the edge of
/// the board
std::vector<Hex> rayCast(const Board &board, Hex origin, Hex direction, int range);

} // namespace Game::Rules::LineOfSight
