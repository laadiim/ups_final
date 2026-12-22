// Testy lobby a místností bez sítě: zprávy se posílají přímo do Lobby::onLine a
// odpovědi se čtou z Connection::out.
#include "Check.hpp"
#include "lobby/Lobby.hpp"

#include <algorithm>
#include <chrono>
#include <string>
#include <string_view>
#include <vector>

namespace {

using agon::Clock;
using agon::lobby::Lobby;
using test::check;

constexpr std::string_view kHash = "0123456789abcdef";
const Clock::time_point T0 = Clock::time_point{} + std::chrono::hours(1);

/// Falešný klient: spojení bez soketu
struct Client {
    agon::net::Connection conn;

    /// Vrátí a smaže vše, co server poslal
    std::vector<std::string> read() {
        std::vector<std::string> lines;
        std::size_t start = 0;
        for (std::size_t nl; (nl = conn.out.find('\n', start)) != std::string::npos; start = nl + 1)
            lines.push_back(conn.out.substr(start, nl - start));
        conn.out.clear();
        return lines;
    }
};

Lobby makeLobby(int maxRooms = 4, int maxPlayers = 8) {
    Lobby::Settings s;
    s.maxRooms = maxRooms;
    s.maxPlayers = maxPlayers;
    s.dataHash = std::string(kHash);
    s.seed = 42;
    return Lobby(s);
}

void say(Lobby& lobby, Client& c, std::string_view line, Clock::time_point now = T0) {
    lobby.onLine(c.conn, line, now);
}

void hello(Lobby& lobby, Client& c, std::string_view nick) {
    say(lobby, c, "HELLO 1 " + std::string(kHash) + " " + std::string(nick));
}

bool startsWith(std::string_view s, std::string_view prefix) {
    return s.substr(0, prefix.size()) == prefix;
}

/// Je mezi řádky nějaký, který začíná `prefix`?
bool has(const std::vector<std::string>& lines, std::string_view prefix) {
    return std::any_of(lines.begin(), lines.end(),
                       [&](const std::string& l) { return startsWith(l, prefix); });
}

std::string first(const std::vector<std::string>& lines) { return lines.empty() ? "" : lines[0]; }

/// Pole `index` (od 0, příkaz je 0) řádku
std::string field(const std::string& line, int index) {
    std::size_t start = 0;
    for (int i = 0; i < index; ++i) {
        start = line.find(' ', start);
        if (start == std::string::npos) return "";
        ++start;
    }
    return line.substr(start, line.find(' ', start) - start);
}

/// Dva hráči v jedné místnosti, výběr hrdinů právě začal
struct Duel {
    Lobby lobby = makeLobby();
    Client alice, bob;

    Duel() {
        hello(lobby, alice, "alice");
        hello(lobby, bob, "bob");
        say(lobby, alice, "CREATE");
        say(lobby, bob, "JOIN 1");
    }

    /// Oba vyberou prvního nabízeného hrdinu; vrátí řádky, které dostal hráč 0
    std::vector<std::string> pickHeroes() {
        std::vector<std::string> a = alice.read();
        bob.read();
        auto pickLine = std::find_if(a.begin(), a.end(),
                                     [](const std::string& l) { return startsWith(l, "PICK_TURN"); });
        const std::string hero0 = field(*pickLine, 3).substr(0, field(*pickLine, 3).find(';'));
        say(lobby, alice, "PICK 0 " + hero0);

        std::vector<std::string> b = bob.read();
        alice.read();
        pickLine = std::find_if(b.begin(), b.end(),
                                [](const std::string& l) { return startsWith(l, "PICK_TURN"); });
        const std::string offered = field(*pickLine, 3);
        say(lobby, bob, "PICK 1 " + offered.substr(0, offered.find(';')));
        bob.read();
        return alice.read();
    }
};

void testHello() {
    Lobby lobby = makeLobby(4, 2);

    Client junk;
    say(lobby, junk, "LIST");
    check(first(junk.read()) == "BYE PROTOCOL" && junk.conn.closing,
          "jiná první zpráva než HELLO → BYE PROTOCOL");

    Client binary;
    say(lobby, binary, std::string("\x01\xff garbage", 10));
    check(first(binary.read()) == "BYE PROTOCOL", "netisknutelné znaky → BYE PROTOCOL");

    Client old;
    say(lobby, old, "HELLO 7 " + std::string(kHash) + " pepa");
    check(first(old.read()) == "FAIL VERSION_MISMATCH 1" && old.conn.closing,
          "jiná verze protokolu → FAIL VERSION_MISMATCH");

    Client hash;
    say(lobby, hash, "HELLO 1 ffffffffffffffff pepa");
    check(first(hash.read()) == "FAIL DATA_MISMATCH " + std::string(kHash),
          "jiný otisk dat → FAIL DATA_MISMATCH");

    Client badNick;
    say(lobby, badNick, "HELLO 1 " + std::string(kHash) + " ne-platná!");
    check(first(badNick.read()) == "BYE PROTOCOL", "neplatná přezdívka v HELLO → BYE PROTOCOL");

    Client a, b, c;
    hello(lobby, a, "alice");
    hello(lobby, b, "bob");
    hello(lobby, c, "carol");
    check(first(a.read()) == "WELCOME lobby", "HELLO → WELCOME lobby");
    check(first(c.read()) == "FAIL SERVER_FULL" && c.conn.closing, "limit hráčů → FAIL SERVER_FULL");
    check(lobby.playerCount() == 2, "odmítnutý hráč se nepřidá");

    say(lobby, a, "QUIT");
    check(first(a.read()) == "BYE QUIT" && a.conn.closing, "QUIT → BYE QUIT");
    check(lobby.playerCount() == 1, "po QUIT hráč zanikne");
}

void testRooms() {
    Lobby lobby = makeLobby(1);
    Client a, b, c;
    hello(lobby, a, "alice");
    hello(lobby, b, "bob");
    hello(lobby, c, "carol");
    a.read(), b.read(), c.read();

    say(lobby, a, "LIST");
    check(first(a.read()) == "ROOMS -", "prázdný seznam místností je ROOMS -");

    say(lobby, a, "CREATE");
    check(first(a.read()) == "JOINED 1 0", "CREATE → JOINED 1 0");
    say(lobby, b, "CREATE");
    check(first(b.read()) == "FAIL ROOM_LIMIT", "limit místností → FAIL ROOM_LIMIT");
    say(lobby, b, "LIST");
    check(first(b.read()) == "ROOMS 1,1,waiting,alice", "ROOMS ukazuje čekající místnost");

    say(lobby, b, "JOIN 99");
    check(first(b.read()) == "FAIL NO_SUCH_ROOM", "neexistující místnost → FAIL NO_SUCH_ROOM");
    say(lobby, b, "JOIN 1");
    const auto joined = b.read();
    check(first(joined) == "JOINED 1 1", "JOIN → JOINED 1 1");
    check(has(joined, "PICK_TURN 0 0 "), "po vstupu začne výběr hrdinů");
    const auto host = a.read();
    check(first(host) == "OPPONENT_JOINED bob", "zakladatel dostane OPPONENT_JOINED");
    check(has(host, "PLAYER 0 alice online") && has(host, "PLAYER 1 bob online"),
          "oba hráči jsou ohlášeni řádky PLAYER");

    say(lobby, c, "JOIN 1");
    check(first(c.read()) == "FAIL ROOM_FULL", "plná místnost → FAIL ROOM_FULL");

    say(lobby, c, "LIST");
    check(first(c.read()) == "ROOMS 1,2,playing,alice", "ROOMS ukazuje hranou místnost");

    // Odchod z čekající místnosti ji zruší
    say(lobby, a, "LEAVE");
    a.read(), b.read();
    check(lobby.roomCount() == 0, "LEAVE během hry ukončí zápas a místnost zanikne");
    say(lobby, c, "CREATE");
    say(lobby, c, "LEAVE");
    check(c.read() == std::vector<std::string>{"JOINED 2 0", "LEFT"} && lobby.roomCount() == 0,
          "LEAVE z čekající místnosti ji zruší");
}

void testStrikes() {
    Lobby lobby = makeLobby();
    Client a;
    hello(lobby, a, "alice");
    a.read();

    say(lobby, a, "JOIN abc");
    check(first(a.read()) == "ERROR MALFORMED", "nečitelné číslo → ERROR MALFORMED");
    say(lobby, a, "JOIN 0");
    check(first(a.read()) == "ERROR INVALID_VALUE", "id 0 → ERROR INVALID_VALUE");
    say(lobby, a, "FROBNICATE");
    check(a.read() == std::vector<std::string>{"ERROR UNKNOWN_COMMAND", "BYE PROTOCOL"},
          "třetí prohřešek → BYE PROTOCOL");

    Client b;
    hello(lobby, b, "bob");
    b.read();
    say(lobby, b, "STEP 0 0,0");
    check(first(b.read()) == "ERROR BAD_STATE", "tah v lobby → ERROR BAD_STATE");
    say(lobby, b, "LIST");
    check(has(b.read(), "ROOMS"), "FAIL ani ERROR nezabrání dalším příkazům");
    say(lobby, b, "PONG");
    check(b.read().empty(), "PONG nemá odpověď");
}

void testHeroSelect() {
    Duel d;
    d.alice.read();
    d.bob.read();

    say(d.lobby, d.bob, "PICK 0 achilles");
    check(first(d.bob.read()) == "ERROR NOT_YOUR_TURN", "PICK mimo pořadí → ERROR NOT_YOUR_TURN");
    say(d.lobby, d.alice, "PICK 0 zeus");
    check(first(d.alice.read()) == "ERROR INVALID_VALUE", "neznámý hrdina → ERROR INVALID_VALUE");

    say(d.lobby, d.alice, "PICK 0 achilles");
    const auto a = d.alice.read();
    check(first(a) == "OK" && has(a, "HERO_PICKED 0 achilles") && has(a, "PICK_TURN 1 1 "),
          "PICK → OK, HERO_PICKED a PICK_TURN pro hráče 1");
    check(!has(d.bob.read(), "PICK_TURN 1 1 achilles"), "druhému se nenabídne stejný hrdina");

    say(d.lobby, d.alice, "PICK 0 heracles");
    check(first(d.alice.read()) == "FAIL STALE", "zastaralá verze → FAIL STALE");
    say(d.lobby, d.bob, "PICK 1 achilles");
    check(first(d.bob.read()) == "ERROR HERO_UNAVAILABLE", "zrcadlový souboj → HERO_UNAVAILABLE");
}

void testRoundStart() {
    Duel d;
    const auto a = d.pickHeroes();
    check(has(a, "ROUND_START 1 "), "po výběru hrdinů začne kolo");
    check(has(a, "SNAPSHOT_BEGIN") && has(a, "SNAPSHOT_END") && has(a, "BOARD 4 4 "),
          "začátek kola nese SNAPSHOT");
    check(has(a, "EVENTS_BEGIN") && has(a, "EV turn_began"), "začátek tahu přijde v EVENTS");
    // Hráč 0 vybíral první, a proto zahajuje (§8)
    check(has(a, "OPTIONS_BEGIN"), "hráč na tahu dostane OPTIONS");
}

/// Oba hráči jen ukončují tahy a berou první nabízená vylepšení, dokud zápas
/// neskončí. Žádná odpověď nesmí být ERROR.
void testPlayThrough() {
    Duel d;
    Client* clients[2] = {&d.alice, &d.bob};
    std::vector<std::string> pending[2]; // co klient pošle v příštím kroku

    bool errors = false;
    bool ended = false;
    int rounds = 0;
    for (int iteration = 0; iteration < 20000 && !ended; ++iteration) {
        bool anything = false;
        for (int seat : {0, 1}) {
            for (const std::string& line : clients[seat]->read()) {
                anything = true;
                if (startsWith(line, "ERROR") || startsWith(line, "BYE")) errors = true;
                if (startsWith(line, "MATCH_ENDED")) ended = true;
                if (startsWith(line, "ROUND_START")) ++rounds;
                if (startsWith(line, "PICK_TURN") && field(line, 2) == std::to_string(seat)) {
                    const std::string heroes = field(line, 3);
                    pending[seat].push_back("PICK " + field(line, 1) + " "
                                            + heroes.substr(0, heroes.find(';')));
                }
                if (startsWith(line, "OPTIONS_BEGIN"))
                    pending[seat].push_back("END_TURN " + field(line, 1));
                if (startsWith(line, "OFFER ")) {
                    const std::string id = field(line, 1);
                    const int picks = std::stoi(field(line, 2));
                    std::string choices = field(line, 4) + ";";
                    for (int i = 0; i < picks; ++i) {
                        const std::size_t semi = choices.find(';');
                        pending[seat].push_back("TAKE " + id + " " + choices.substr(0, semi));
                        choices.erase(0, semi + 1);
                    }
                }
            }
        }
        for (int seat : {0, 1}) {
            for (const std::string& line : pending[seat]) say(d.lobby, *clients[seat], line);
            if (!pending[seat].empty()) anything = true;
            pending[seat].clear();
        }
        if (!anything) break;
    }
    check(!errors, "platný klient nikdy nedostane ERROR ani BYE");
    check(rounds >= 1, "odehraje se aspoň jedno kolo");
    if (ended) check(d.lobby.roomCount() == 0, "po MATCH_ENDED místnost zanikne");
}

void testOutage() {
    using std::chrono::seconds;

    // Krátký výpadek: hra se pozastaví a po návratu pokračuje
    {
        Duel d;
        d.pickHeroes();
        d.bob.read();

        d.lobby.onDisconnect(d.bob.conn, T0);
        check(first(d.alice.read()) == "OPPONENT_STATUS 1 offline 60", "soupeř se dozví o výpadku");
        say(d.lobby, d.alice, "END_TURN 0");
        check(first(d.alice.read()) == "FAIL PAUSED", "během pauzy → FAIL PAUSED");

        Client bob2;
        say(d.lobby, bob2, "HELLO 1 " + std::string(kHash) + " bob", T0 + seconds(10));
        const auto b = bob2.read();
        check(first(b) == "WELCOME game 1 1" && has(b, "SNAPSHOT_BEGIN"),
              "návrat → WELCOME game a SNAPSHOT");
        const auto a = d.alice.read();
        check(first(a) == "OPPONENT_STATUS 1 online" && has(a, "OPTIONS_BEGIN"),
              "soupeř se dozví o návratu a hráč na tahu dostane znovu OPTIONS");
    }

    // Dlouhý výpadek: kontumace a návrat do lobby
    {
        Duel d;
        d.pickHeroes();
        d.lobby.onDisconnect(d.bob.conn, T0);
        d.alice.read();

        d.lobby.tick(T0 + seconds(59));
        check(d.alice.read().empty(), "před uplynutím 60 s se nic neděje");
        d.lobby.tick(T0 + seconds(61));
        const auto a = d.alice.read();
        check(first(a) == "OPPONENT_STATUS 1 gone" && has(a, "MATCH_ENDED 0 0 0 forfeit"),
              "po 60 s → OPPONENT_STATUS gone a kontumace");
        check(d.lobby.roomCount() == 0 && d.lobby.playerCount() == 1,
              "místnost zanikne a vypadlý hráč je odebrán");
        say(d.lobby, d.alice, "LIST");
        check(first(d.alice.read()) == "ROOMS -", "vítěz je zpátky v lobby");
    }

    // Výpadek v lobby: relace hned zaniká
    {
        Lobby lobby = makeLobby();
        Client a;
        hello(lobby, a, "alice");
        say(lobby, a, "CREATE");
        lobby.onDisconnect(a.conn, T0);
        check(lobby.playerCount() == 0 && lobby.roomCount() == 0,
              "výpadek mimo hru zruší relaci i čekající místnost");
    }
}

void testQuitInGame() {
    Duel d;
    d.pickHeroes();
    d.bob.read();

    say(d.lobby, d.alice, "QUIT");
    const auto a = d.alice.read();
    check(a.size() == 1 && a[0] == "BYE QUIT" && d.alice.conn.closing,
          "QUIT ve hře → odcházející dostane jen BYE QUIT");
    check(has(d.bob.read(), "MATCH_ENDED 1 0 0 forfeit"), "QUIT ve hře → soupeř vyhrál kontumačně");
    check(d.lobby.roomCount() == 0 && d.lobby.playerCount() == 1,
          "po QUIT ve hře místnost i hráč zaniknou");
    say(d.lobby, d.bob, "LIST");
    check(first(d.bob.read()) == "ROOMS -", "soupeř je po QUIT zpátky v lobby");
}

/// Seznam místností se musí vejít do jednoho řádku (§1, §6)
void testLongRoomList() {
    Lobby lobby = makeLobby(100, 200);
    std::vector<Client> clients(62);
    for (std::size_t i = 0; i < 60; ++i) {
        const std::string n = std::to_string(100 + i);
        hello(lobby, clients[i], "dlouhy_nick__" + n);
        say(lobby, clients[i], "CREATE");
    }
    // První místnost se hraje, musí tedy ustoupit čekajícím
    hello(lobby, clients[60], "souper");
    say(lobby, clients[60], "JOIN 1");
    hello(lobby, clients[61], "divak");
    clients[61].read();
    say(lobby, clients[61], "LIST");
    const std::string line = first(clients[61].read());
    check(line.size() + 1 <= 1024 && line.size() > 950, "dlouhý ROOMS se vejde do 1024 B");
    check(startsWith(line, "ROOMS 2,1,waiting,dlouhy_nick__101;"), "čekající místnosti jsou první");
    check(line.find("playing") == std::string::npos, "hraná místnost ustoupí čekajícím");
    check(line.size() > 16 && line.compare(line.size() - 16, 13, "dlouhy_nick__") == 0,
          "poslední místnost v seznamu je celá");
}

void testTakeover() {
    Duel d;
    d.pickHeroes();
    d.bob.read();

    Client bob2;
    hello(d.lobby, bob2, "bob");
    check(first(d.bob.read()) == "BYE REPLACED" && d.bob.conn.closing && !d.bob.conn.player,
          "stejná přezdívka → staré spojení dostane BYE REPLACED");
    check(first(bob2.read()) == "WELCOME game 1 1", "nové spojení převezme rozehranou hru");
    check(d.alice.read().empty(), "převzetí bez výpadku soupeři nic neohlásí");

    // onDisconnect starého spojení už hráče nesmí ovlivnit
    d.lobby.onDisconnect(d.bob.conn, T0);
    check(d.alice.read().empty() && d.lobby.findPlayer("bob")->online(),
          "zavření nahrazeného spojení není výpadek");
}

} // namespace

void runLobbyTests() {
    testHello();
    testRooms();
    testStrikes();
    testHeroSelect();
    testRoundStart();
    testPlayThrough();
    testOutage();
    testTakeover();
    testQuitInGame();
    testLongRoomList();
}
