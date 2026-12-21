#include "Movement.hpp"

#include "rules/RoundState.hpp"
#include "rules/Terrain.hpp"

#include <functional>
#include <queue>
#include <tuple>
#include <utility>

namespace Game::Rules::Movement {

namespace {

bool canPhaseVia(const Board &board, Hex through, Hex target, Hex enemy) {
  const Terrain t = board.terrainAt(through);
  return (t == Terrain::Boulder || t == Terrain::Omphalos) &&
         board.isPassable(target) && target != enemy;
}

} // namespace

int stepCost(const Board &board, const HeroState &hero, Hex target) {
  const Terrain terrain = board.terrainAt(target);
  if (!isPassable(terrain))
    return kImpassableCost;
  return terrain == Terrain::Scree ? hero.screeCost() : 1;
}

bool canStep(const RoundState &round, const HeroState &hero, Hex target) {
  if (round.isOver())
    return false;
  // On the board first: the arithmetic below is only safe for real hexes
  if (!round.board().contains(target))
    return false;
  if (!adjacent(hero.position, target))
    return false;
  if (!round.board().isPassable(target))
    return false;
  if (target == round.enemyOf(hero).position)
    return false;
  return stepCost(round.board(), hero, target) <= hero.mp;
}

std::vector<Hex> legalSteps(const RoundState &round, const HeroState &hero) {
  std::vector<Hex> result;
  for (Hex h : hero.position.neighbours())
    if (canStep(round, hero, h))
      result.push_back(h);
  return result;
}

std::vector<Hex> legalSlices(const RoundState &round, const HeroState &hero) {
  const Hex enemy = round.enemyOf(hero).position;
  if (!adjacent(hero.position, enemy))
    return {};
  if (round.slicesUsed() >= round.rules().sliceCap)
    return {};

  std::vector<Hex> result;
  for (Hex h : hero.position.neighbours())
    if (adjacent(h, enemy) && canStep(round, hero, h))
      result.push_back(h);
  return result;
}

bool hasPhase(const HeroState &hero) {
  return hero.definition().passive == HeroPassive::WingedSandals &&
         !hero.sandalsUsedThisTurn;
}

std::optional<Hex> phaseThrough(Hex from, Hex to) {
  for (Hex d : kDirections)
    if (from + d * 2 == to)
      return from + d;
  return std::nullopt;
}

int phaseCost(const Board &board, const HeroState &hero, Hex target) {
  const int landing = stepCost(board, hero, target);
  // Adding 1 to kImpassableCost would overflow
  return landing == kImpassableCost ? kImpassableCost : 1 + landing;
}

bool canPhase(const RoundState &round, const HeroState &hero, Hex target) {
  if (round.isOver() || !hasPhase(hero))
    return false;
  const std::optional<Hex> through = phaseThrough(hero.position, target);
  if (!through)
    return false;
  return canPhaseVia(round.board(), *through, target, round.enemyOf(hero).position) &&
         phaseCost(round.board(), hero, target) <= hero.mp;
}

std::vector<Hex> legalPhases(const RoundState &round, const HeroState &hero) {
  std::vector<Hex> result;
  for (Hex d : kDirections) {
    const Hex target = hero.position + d * 2;
    if (canPhase(round, hero, target))
      result.push_back(target);
  }
  return result;
}

std::map<Hex, int> reachable(const RoundState &round, const HeroState &hero) {
  // Dijkstra rather than breadth-first because scree costs two, and over
  // (hex, sandals spent) pairs because Perseus' one pass per turn changes what
  // lies beyond
  using State = std::pair<Hex, bool>;
  using Item = std::tuple<int, Hex, bool>; // cost first, so the queue orders by it

  const Board &board = round.board();
  const Hex enemy = round.enemyOf(hero).position;

  std::map<State, int> best;
  std::priority_queue<Item, std::vector<Item>, std::greater<>> queue;

  const auto relax = [&](Hex h, bool spent, int cost) {
    if (cost > hero.mp)
      return;
    const auto it = best.find({h, spent});
    if (it != best.end() && it->second <= cost)
      return;
    best[{h, spent}] = cost;
    queue.emplace(cost, h, spent);
  };

  relax(hero.position, !hasPhase(hero), 0);

  while (!queue.empty()) {
    const auto [spentMp, cur, sandalsSpent] = queue.top();
    queue.pop();
    if (spentMp > best[{cur, sandalsSpent}])
      continue; // an outdated entry, a cheaper way was found since

    for (Hex n : cur.neighbours()) {
      if (n == enemy || !board.isPassable(n))
        continue;
      relax(n, sandalsSpent, spentMp + stepCost(board, hero, n));
    }

    if (sandalsSpent)
      continue;
    for (Hex d : kDirections) {
      const Hex landing = cur + d * 2;
      if (canPhaseVia(board, cur + d, landing, enemy))
        relax(landing, true, spentMp + phaseCost(board, hero, landing));
    }
  }

  std::map<Hex, int> result;
  for (const auto &[state, cost] : best) {
    const Hex h = state.first;
    if (h == hero.position)
      continue;
    const auto it = result.find(h);
    if (it == result.end() || cost < it->second)
      result[h] = cost;
  }
  return result;
}

} // namespace Game::Rules::Movement
