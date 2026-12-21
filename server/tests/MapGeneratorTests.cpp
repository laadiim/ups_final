// Map generation (§5) (C# tests/MapGeneratorTests.cs)

#include "Arena.hpp"
#include "Check.hpp"

#include "rules/MapGenerator.hpp"

#include <cstdio>
#include <string>

using namespace test;

namespace {

constexpr std::uint64_t kSweep = 1000;

int countOf(const Board &board, Terrain t) {
  int n = 0;
  for (Hex h : board.hexes())
    n += board.at(h) == t;
  return n;
}

bool symmetric(const Board &board) {
  for (Hex h : board.hexes())
    if (board.at(h) != board.at(h.mirror()))
      return false;
  return true;
}

void sweep() {
  const RulesConfig rules;
  bool allSymmetric = true;
  bool allValid = true;
  bool shrinesOk = true;
  bool budgetsOk = true;

  for (std::uint64_t seed = 0; seed < kSweep; ++seed) {
    const auto result = MapGenerator::generate(seed, rules);
    const Board &board = result.board;

    allSymmetric = allSymmetric && symmetric(board);
    allValid = allValid && !result.usedFallback && MapGenerator::validate(board);

    // Exactly two shrines, one in each half, both in the band
    const auto shrines = board.shrineHexes();
    int firstHalf = 0;
    for (Hex h : shrines) {
      firstHalf += h.isFirstPlayerHalf();
      shrinesOk = shrinesOk && h.length() >= rules.shrineBandMin &&
                  h.length() <= rules.shrineBandMax;
    }
    shrinesOk = shrinesOk && shrines.size() == 2 && firstHalf == 1;

    if (seed < 200) {
      const int chasms = countOf(board, Terrain::Chasm);
      budgetsOk = budgetsOk && countOf(board, Terrain::Boulder) == rules.boulderBudget * 2 &&
                  countOf(board, Terrain::Scree) == rules.screeBudget * 2 &&
                  chasms >= rules.chasmMin * 2 && chasms <= rules.chasmMax * 2;
    }
  }

  check(allSymmetric, "every generated board is half-turn symmetric");
  check(allValid, "every generated board validates without the fallback");
  check(shrinesOk, "two shrines, one in each half, in the band");
  check(budgetsOk, "terrain budgets are respected");
}

void generationIsDeterministicForASeed() {
  const Board a = MapGenerator::generate(12345).board;
  const Board b = MapGenerator::generate(12345).board;
  bool same = true;
  for (Hex h : a.hexes())
    same = same && a.at(h) == b.at(h);
  check(same, "generation is deterministic for a seed");
}

void theFallbackBoardValidates() {
  const Board board = MapGenerator::fallback();
  check(MapGenerator::validate(board) && symmetric(board), "the fallback board validates");
}

/// §5.6 measured 22 % rejected boards over the first thousand seeds (1.3
/// attempts per board). Far from that means the budgets or the walk are wrong.
void rejectionRateIsInTheDocumentedBallpark() {
  const RulesConfig rules;
  std::uint64_t rejected = 0;
  int attempts = 0;
  for (std::uint64_t seed = 0; seed < kSweep; ++seed) {
    rejected += !MapGenerator::validate(MapGenerator::attempt(seed, rules));
    attempts += MapGenerator::generate(seed, rules).attempts;
  }
  const double rate = static_cast<double>(rejected) / kSweep;
  std::printf("  map generator: %.1f %% rejected over %llu seeds, %.2f attempts per board "
              "(GDD §5.6: 22 %%, 1.3)\n",
              rate * 100, static_cast<unsigned long long>(kSweep),
              static_cast<double>(attempts) / kSweep);
  check(rate <= 0.60, "the rejection rate is in the documented ballpark");
}

} // namespace

void runMapGeneratorTests() {
  sweep();
  generationIsDeterministicForASeed();
  theFallbackBoardValidates();
  rejectionRateIsInTheDocumentedBallpark();
}
