#include "session/Player.hpp"

#include "log/Log.hpp"

namespace agon::session {

void Player::send(std::string_view line) {
    if (conn) conn->send(line);
}

void Player::sendAll(const std::vector<std::string>& lines) {
    for (const std::string& line : lines) send(line);
}

void Player::fail(std::string_view code) { send(std::string("FAIL ").append(code)); }

void Player::error(std::string_view code) {
    if (!conn) return;
    conn->send(std::string("ERROR ").append(code));
    ++conn->strikes;
    log::warn(nick_ + ": ERROR " + std::string(code) + ", prohřešek "
              + std::to_string(conn->strikes) + "/" + std::to_string(net::kMaxStrikes));
    if (conn->strikes >= net::kMaxStrikes) {
        log::warn(nick_ + ": BYE PROTOCOL, příliš mnoho prohřešků");
        conn->bye("PROTOCOL");
    }
}

std::string describe(const net::Connection& conn) {
    return conn.player ? conn.player->nick() : "spojení z " + conn.peer;
}

} // namespace agon::session
