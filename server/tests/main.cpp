// Jednoduché testy bez frameworku: každá kontrola, která selže, se vypíše a test skončí
// nenulovým kódem.
#include "Check.hpp"
#include "config/Config.hpp"
#include "rules/Board.hpp"
#include "rules/Hex.hpp"
#include "rules/RulesConfig.hpp"
#include "rules/Terrain.hpp"

#include <climits>
#include <cstdio>
#include <stdexcept>
#include <unordered_set>
#include <vector>

// Tests of the rest of the rules, one file per area
void runCombatTests();
void runRoundTests();
void runAbilityTests();
void runMatchStateTests();
void runMapGeneratorTests();
void runMatchTests();
void runLobbyTests();

namespace {

using test::check;

void testHex() {
    using namespace Game::Rules;

    check(range(4).size() == 61, "plocha o poloměru 4 má 61 polí");
    check(ring(3).size() == 18, "prstenec 3 má 18 polí");
    check(distance({-4, 4}, {4, -4}) == 8, "startovní pole jsou 8 od sebe");
    check(adjacent({0, 1}, {1, 0}), "(0,1) a (1,0) sousedí");
    check(range(1).front() == Hex{-1, 0}, "kanonické pořadí začíná q = -radius");

    const std::vector<Hex> board = range(4);

    bool neighboursOk = true;
    for (Hex h : board) {
        const auto around = h.neighbours();
        const std::unordered_set<Hex> distinct(around.begin(), around.end());
        neighboursOk = neighboursOk && distinct.size() == 6;
        for (Hex n : around) neighboursOk = neighboursOk && distance(h, n) == 1;
    }
    check(neighboursOk, "každé pole má šest různých sousedů ve vzdálenosti 1");

    // Poloviny mají po 30 polích, střed (Omfalos) nepatří žádné a zrcadlo pole leží
    // vždy v druhé polovině.
    int first = 0;
    int second = 0;
    bool mirrorOk = Hex{}.mirror() == Hex{} && !Hex{}.isFirstPlayerHalf();
    for (Hex h : board) {
        mirrorOk = mirrorOk && h.mirror().mirror() == h;
        if (h == Hex{}) continue;
        if (h.isFirstPlayerHalf()) ++first;
        else ++second;
        mirrorOk = mirrorOk && h.isFirstPlayerHalf() != h.mirror().isFirstPlayerHalf();
    }
    check(first == 30 && second == 30, "poloviny mají po 30 polích");
    check(mirrorOk, "zrcadlo je otočení o 180° do druhé poloviny");

    std::unordered_set<Hex> byRing;
    std::size_t ringTotal = 0;
    for (int radius = 0; radius <= 4; ++radius)
        for (Hex h : ring(radius)) {
            byRing.insert(h);
            ++ringTotal;
        }
    check(ringTotal == 61 && byRing.size() == 61, "prstence 0–4 rozdělí plochu bez překryvu");

    // Pro všechny dvojice polí a oba posuny: distance + 1 polí, z a do b, po sousedních polích.
    bool lineOk = true;
    for (Hex a : board)
        for (Hex b : board)
            for (Nudge nudge : {Nudge::Plus, Nudge::Minus}) {
                const auto path = line(a, b, nudge);
                lineOk = lineOk && path.size() == std::size_t(distance(a, b)) + 1
                         && path.front() == a && path.back() == b;
                for (std::size_t i = 1; i < path.size(); ++i)
                    lineOk = lineOk && adjacent(path[i - 1], path[i]);
            }
    check(lineOk, "přímka vede z a do b po sousedních polích");

    // Přímka z (0,0) do (1,1) běží po hraně mezi (1,0) a (0,1). Každý posun ji musí
    // svést na jinou stranu, jinak viditelnost (R11) neuvidí obě sousední pole.
    check(line({0, 0}, {1, 1})[1] == Hex{1, 0}
              && line({0, 0}, {1, 1}, Nudge::Minus)[1] == Hex{0, 1},
          "přímka po hraně: posuny vedou na opačné strany");

    check(pushDirection({-4, 0}, {0, 0}) == kDirections[0], "střela na východ tlačí na východ");
    check(pushDirection({1, 0}, {0, 0}) == kDirections[3], "seknutí tlačí směrem od útočníka");

    bool threw = false;
    try {
        unitStep({0, 0}, {2, 0});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    check(threw, "unitStep mezi nesousedními poli vyhodí výjimku");
}

void testTerrain() {
    using namespace Game::Rules;
    const RulesConfig rules;

    check(moveCost(Terrain::Open, rules) == 1 && moveCost(Terrain::Shrine, rules) == 1,
          "volné pole a svatyně stojí 1 bod pohybu");
    check(moveCost(Terrain::Scree, rules) == 2, "suť stojí 2 body pohybu");
    check(!isPassable(Terrain::Boulder) && !isPassable(Terrain::Chasm)
              && !isPassable(Terrain::Omphalos),
          "na balvan, propast ani Omfalos se nevstoupí");
    check(moveCost(Terrain::Chasm, rules) == kImpassableCost, "propast nemá cenu pohybu");

    // R8: tlačení do propasti vstoupí, R6: přes balvan ne.
    check(!blocksPush(Terrain::Chasm) && !blocksSight(Terrain::Chasm),
          "propast neblokuje tlačení ani výhled");
    check(blocksPush(Terrain::Boulder) && blocksSight(Terrain::Boulder),
          "balvan blokuje tlačení i výhled");
    check(blocksPush(Terrain::Omphalos) && blocksSight(Terrain::Omphalos),
          "Omfalos se chová jako balvan");
    // R7: suť zpomalí chůzi, ale ne tlačení, a výhled neblokuje.
    check(isPassable(Terrain::Scree) && !blocksPush(Terrain::Scree) && !blocksSight(Terrain::Scree),
          "suť jen zpomalí chůzi");

    check(distance(rules.startA(), rules.startB()) == 8, "startovní pole jsou 8 od sebe");
    check(rules.startA().isFirstPlayerHalf() && !rules.startB().isFirstPlayerHalf()
              && rules.startB() == rules.startA().mirror(),
          "starty leží v opačných polovinách a jsou si zrcadlem");
    check(rules.roundDeadlineTurn() == 24, "kolo končí nejpozději v tahu 24");
}

void testBoard() {
    using namespace Game::Rules;

    Board board;
    check(board.count() == 61 && board.hexes() == range(4), "plocha má 61 polí v kanonickém pořadí");
    check(board.at(Hex{}) == Terrain::Omphalos, "uprostřed je Omfalos");

    // contains() a index musí sedět s range() i daleko za okrajem plochy.
    bool containsOk = true;
    for (Hex h : range(8)) containsOk = containsOk && board.contains(h) == (h.length() <= 4);
    for (int q : {INT_MIN, -5, 5, INT_MAX})
        for (int r : {INT_MIN, -5, 0, 5, INT_MAX}) containsOk = containsOk && !board.contains({q, r});
    check(containsOk, "contains() pozná pole na ploše i extrémní souřadnice");

    bool roundTrip = true;
    for (Hex h : board.hexes()) {
        Board b;
        b.set(h, Terrain::Scree);
        for (Hex other : b.hexes())
            roundTrip = roundTrip
                        && (b.at(other) == Terrain::Scree) == (other == h);
    }
    check(roundTrip, "set() změní právě jedno pole");

    bool threw = false;
    try {
        board.set({5, 0}, Terrain::Boulder);
    } catch (const std::out_of_range&) {
        threw = true;
    }
    check(threw, "set() mimo plochu vyhodí výjimku");

    // Mimo plochu: propast pro chůzi a výhled, ale zastaví tlačení.
    check(board.terrainAt({5, 0}) == Terrain::Chasm && !board.isPassable({5, 0})
              && !board.blocksSight({5, 0}) && board.moveCost({5, 0}) == kImpassableCost,
          "mimo plochu se chová jako propast");
    check(board.stopsPush({5, 0}) && board.stopsPush(Hex{}) && !board.stopsPush({1, 0}),
          "okraj plochy a Omfalos zastaví tlačení");
    check(board.blockingNeighbours({4, -4}) == 3 && board.blockingNeighbours({1, 0}) == 1,
          "roh má 3 blokující sousedy, pole u středu 1");

    Board copy = board;
    copy.set({1, 0}, Terrain::Boulder);
    check(board.at({1, 0}) == Terrain::Open, "kopie plochy je nezávislá");

    // §8: 61 polí, po pádu prstenců 4, 3 a 2 zbývá 37, 19 a 7. Omfalos není průchozí.
    Board shore;
    const auto walkable = [&shore] {
        int n = 0;
        for (Hex h : shore.hexes()) n += shore.isPassable(h);
        return n;
    };
    check(walkable() == 60, "na začátku je 60 průchozích polí");
    check(shore.nextRingToFall() == ring(4), "jako první padá prstenec 4");
    check(shore.collapseOutermostRing() == ring(4) && walkable() == 36, "po pádu prstence 4 zbývá 37 polí");
    check(shore.collapseOutermostRing().size() == 18 && walkable() == 18, "po pádu prstence 3 zbývá 19 polí");
    check(shore.collapseOutermostRing().size() == 12 && walkable() == 6, "po pádu prstence 2 zbývá 7 polí");
    check(shore.collapseOutermostRing().empty() && shore.nextRingToFall().empty()
              && shore.survivingRadius() == 1 && walkable() == 6,
          "vnitřní prstenec nikdy nepadá");

    // Ze středu jsou všichni sousedé ve vzdálenosti 1 a 1 od středu, rozhodne q a pak r.
    check(board.nearestFreeHex(Hex{}, {{-1, 0}}) == Hex{-1, 1}, "nejbližší volné pole");
    Board full;
    for (Hex h : full.hexes()) full.set(h, Terrain::Boulder);
    check(!full.nearestFreeHex(Hex{}).has_value(), "bez průchozího pole není kam dopadnout");
}

void testConfig() {
    agon::Config cfg;
    std::string error;

    check(agon::Config::parse({"--port", "5000", "--max-rooms", "4"}, cfg, error)
              && cfg.port == 5000 && cfg.maxRooms == 4,
          "parametry z příkazové řádky");

    agon::Config bad;
    check(!agon::Config::parse({"--port", "70000"}, bad, error), "port mimo rozsah je chyba");
    check(!agon::Config::parse({"--port"}, bad, error), "chybějící hodnota je chyba");

    agon::Config local;
    check(agon::Config::parse({"--local"}, local, error) && local.bind == "127.0.0.1",
          "lokální režim naslouchá jen na loopbacku");
}

} // namespace

int main() {
    testHex();
    testTerrain();
    testBoard();
    testConfig();
    runCombatTests();
    runRoundTests();
    runAbilityTests();
    runMatchStateTests();
    runMapGeneratorTests();
    runMatchTests();
    runLobbyTests();

    if (test::failures() == 0) std::puts("vše prošlo");
    return test::failures() == 0 ? 0 : 1;
}
