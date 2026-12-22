#pragma once

#include "net/Connection.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace agon::session {

/// Hráč identifikovaný přezdívkou (§4.1). Přežije pád spojení: během hry zůstane
/// 60 s bez spojení (`conn == nullptr`) a nový HELLO se stejnou přezdívkou ho
/// převezme. Vlastní ho lobby::Lobby, jen ta ho smí zrušit.
class Player {
public:
    explicit Player(std::string nick) : nick_(std::move(nick)) {}

    const std::string& nick() const { return nick_; }
    bool online() const { return conn != nullptr; }

    /// Pošle řádek. Bez spojení se zahodí: po návratu dostane hráč celý stav znovu
    /// (§4.4), takže se nic neztratí.
    void send(std::string_view line);
    void sendAll(const std::vector<std::string>& lines);

    /// `FAIL <code>`: oprávněné odmítnutí, bez prohřešku
    void fail(std::string_view code);
    /// `ERROR <code>` a prohřešek; třetí znamená BYE PROTOCOL (§12.1)
    void error(std::string_view code);

    net::Connection* conn = nullptr;
    /// Místnost, ve které hráč je (čeká nebo hraje)
    std::optional<int> roomId;
    /// Kdy vyprší 60 s na návrat po výpadku během hry
    std::optional<Clock::time_point> goneAt;

private:
    std::string nick_;
};

/// Kdo je na druhém konci, do logu: přezdívka, před HELLO adresa
std::string describe(const net::Connection& conn);

} // namespace agon::session
