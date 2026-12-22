#pragma once

#include <chrono>
#include <string>
#include <string_view>

namespace agon {

using Clock = std::chrono::steady_clock;

namespace session {
class Player;
}

namespace net {

/// Časové limity spojení (protokol §4.1, §4.2)
inline constexpr auto kHelloTimeout = std::chrono::seconds(5);
inline constexpr auto kPingAfter = std::chrono::seconds(5);
inline constexpr auto kSilenceTimeout = std::chrono::seconds(15);

/// Prohřešků na spojení, po kterých přijde BYE PROTOCOL (§3)
inline constexpr int kMaxStrikes = 3;

/// Jedno spojení TCP. Žije jen tak dlouho jako soket; hráč (session::Player) ho
/// přežije, aby šlo po výpadku navázat. Do soketu se nikdy nepíše přímo: zprávy se
/// přidají do `out` a smyčka poll() je odešle, až to soket dovolí.
struct Connection {
    int fd = -1;
    std::string peer = "?"; // adresa klienta `ip:port`, jen do logu
    std::string in;  // přijaté bajty, které ještě netvoří celý řádek
    std::string out; // zprávy čekající na odeslání
    int strikes = 0;
    Clock::time_point connectedAt{};
    Clock::time_point lastRecv{};
    Clock::time_point lastSend{};

    /// Hráč po platném HELLO, jinak nullptr
    session::Player* player = nullptr;

    /// Spojení se zavře po tomto průchodu smyčkou; `out` se ještě zkusí odeslat
    bool closing = false;
    /// Soket je mrtvý, nic se už neodesílá
    bool dead = false;

    /// Přidá řádek do fronty. Po BYE se už nic dalšího neposílá.
    void send(std::string_view line) {
        if (closing || dead) return;
        out.append(line);
        out += '\n';
    }

    /// Pošle `BYE <reason>` a označí spojení k zavření (§12.3)
    void bye(std::string_view reason) {
        send(std::string("BYE ").append(reason));
        closing = true;
    }

    /// Zavře spojení bez BYE (po FAIL VERSION_MISMATCH apod.)
    void close() { closing = true; }
};

} // namespace net
} // namespace agon
