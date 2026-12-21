#include "session/Player.hpp"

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
    if (++conn->strikes >= net::kMaxStrikes) conn->bye("PROTOCOL");
}

} // namespace agon::session
