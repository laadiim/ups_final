#include "MapGenerator.hpp"

#include "rules/Random.hpp"
#include "rules/Terrain.hpp"

#include <algorithm>
#include <queue>
#include <utility>
#include <vector>

namespace Game::Rules::MapGenerator {

namespace {

/// Seeds a hex, staggers away from it and paints on the way. Rolling every hex
/// on its own would give an even scatter of single boulders; short walks make
/// clumps of two or three, and clumps make corners (§5.3).
void paintClumps(Board &board, Random &rng, const std::vector<Hex> &half,
                 const std::set<Hex> &guarded, Terrain kind, int budget,
                 int walkLength, const RulesConfig &rules, Hex start) {
  if (half.empty())
    return;

  int placed = 0;
  int attemptsLeft = budget * 40; // bounded so the loop always ends

  while (placed < budget && attemptsLeft-- > 0) {
    Hex cur = half[rng.next(static_cast<int>(half.size()))];

    for (int step = 0; step < walkLength && placed < budget; ++step) {
      const bool paintable =
          cur.isFirstPlayerHalf() && board.contains(cur) &&
          board.at(cur) == Terrain::Open && !guarded.count(cur) &&
          (kind != Terrain::Chasm || distance(cur, start) > rules.chasmStartClearance);

      if (paintable) {
        board.set(cur, kind);
        ++placed;
      }

      std::vector<Hex> next;
      for (Hex n : cur.neighbours())
        if (board.contains(n) && n.isFirstPlayerHalf())
          next.push_back(n);
      if (next.empty())
        break;
      cur = next[rng.next(static_cast<int>(next.size()))];
    }
  }
}

/// An open hex in the shrine band, with room to fight around it (§5.3)
void placeShrine(Board &board, Random &rng, const std::vector<Hex> &half,
                 const RulesConfig &rules) {
  std::vector<Hex> band;
  for (Hex h : half) {
    if (h.length() < rules.shrineBandMin || h.length() > rules.shrineBandMax)
      continue;
    if (board.at(h) != Terrain::Open)
      continue;
    const auto around = h.neighbours();
    const auto passable = std::count_if(around.begin(), around.end(),
                                        [&board](Hex n) { return board.isPassable(n); });
    if (passable >= 3)
      band.push_back(h);
  }

  if (!band.empty())
    board.set(band[rng.next(static_cast<int>(band.size()))], Terrain::Shrine);
}

/// The half-turn: plain negation, no special case but the origin, which is its
/// own mirror and therefore the Omphalos (Appendix A)
void mirrorFirstHalf(Board &board) {
  for (Hex h : board.hexes())
    if (h.isFirstPlayerHalf())
      board.set(h.mirror(), board.at(h));
}

} // namespace

Result generate(std::uint64_t seed, const RulesConfig &rules) {
  for (int i = 0; i < rules.maxAttempts; ++i) {
    const std::uint64_t trySeed = seed + static_cast<std::uint64_t>(i);
    Board board = attempt(trySeed, rules);
    if (validate(board))
      return {std::move(board), trySeed, i + 1, false};
  }

  // A retry loop that cannot end is a worse bug than a boring board (§5.6)
  return {fallback(rules), seed, rules.maxAttempts, true};
}

Board attempt(std::uint64_t seed, const RulesConfig &rules) {
  Random rng(seed);
  Board board(rules);

  std::vector<Hex> half;
  for (Hex h : board.hexes())
    if (h.isFirstPlayerHalf())
      half.push_back(h);

  const Hex start = rules.startA();
  std::set<Hex> guarded{start};
  for (Hex n : start.neighbours())
    guarded.insert(n);

  const int chasmBudget = rng.next(rules.chasmMin, rules.chasmMax + 1);

  paintClumps(board, rng, half, guarded, Terrain::Boulder, rules.boulderBudget,
              rules.boulderWalk, rules, start);
  paintClumps(board, rng, half, guarded, Terrain::Scree, rules.screeBudget,
              rules.screeWalk, rules, start);
  paintClumps(board, rng, half, guarded, Terrain::Chasm, chasmBudget,
              rules.chasmWalk, rules, start);

  placeShrine(board, rng, half, rules);
  mirrorFirstHalf(board);
  return board;
}

bool validate(const Board &board) {
  const RulesConfig &rules = board.rules();
  const Hex startA = rules.startA();
  const Hex startB = rules.startB();

  // 2. Breathing room: every neighbour of each start hex is passable
  for (Hex start : {startA, startB}) {
    if (!board.isPassable(start))
      return false;
    for (Hex n : start.neighbours())
      if (board.contains(n) && !board.isPassable(n))
        return false;
  }

  // 3. No chasm ambush: no chasm within two hexes of a start
  for (Hex h : board.hexes())
    if (board.at(h) == Terrain::Chasm &&
        (distance(h, startA) <= rules.chasmStartClearance ||
         distance(h, startB) <= rules.chasmStartClearance))
      return false;

  // 4. Density ceiling: at most 40 % of the board is impassable
  int impassable = 0;
  for (Hex h : board.hexes())
    impassable += !board.isPassable(h);
  if (impassable * 100 > static_cast<int>(board.count()) * rules.maxImpassablePercent)
    return false;

  // 5. Room at the end (not in the GDD). Ring 1 never falls (§8), and a hero
  //    on a falling ring lands on the nearest free hex. With no passable hex
  //    left on ring 1, both heroes would be left standing in the sea, unable to
  //    move, until the deadline. The C# generator made such a board for about
  //    4 % of seeds; at least two passable hexes give both heroes a place.
  if (rules.boardRadius >= 2) {
    int inner = 0;
    for (Hex h : ring(1))
      inner += board.isPassable(h);
    if (inner < 2)
      return false;
  }

  // 1. Connectivity: walking from one start reaches the other and both shrines
  const std::vector<Hex> shrines = board.shrineHexes();
  if (shrines.size() != 2)
    return false;

  const std::set<Hex> reached = floodFill(board, startA);
  if (!reached.count(startB))
    return false;
  for (Hex shrine : shrines)
    if (!reached.count(shrine))
      return false;

  return true;
}

std::set<Hex> floodFill(const Board &board, Hex from) {
  std::set<Hex> seen;
  if (!board.isPassable(from))
    return seen;

  std::queue<Hex> queue;
  queue.push(from);
  seen.insert(from);

  while (!queue.empty()) {
    const Hex cur = queue.front();
    queue.pop();
    for (Hex n : cur.neighbours())
      if (board.isPassable(n) && seen.insert(n).second)
        queue.push(n);
  }
  return seen;
}

Board fallback(const RulesConfig &rules) {
  Board board(rules);
  for (Hex h : {Hex{1, 1}, Hex{2, 1}})
    board.set(h, Terrain::Boulder);
  for (Hex h : {Hex{0, 2}, Hex{1, 2}})
    board.set(h, Terrain::Scree);
  board.set({-1, 3}, Terrain::Shrine);
  mirrorFirstHalf(board);
  return board;
}

} // namespace Game::Rules::MapGenerator
