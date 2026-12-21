#include "protocol/Message.hpp"

#include <algorithm>
#include <charconv>

namespace agon::protocol {

Message split(std::string_view line) {
    Message m;
    std::size_t pos = line.find(' ');
    m.command = std::string(line.substr(0, pos));
    while (pos != std::string_view::npos) {
        const std::size_t start = pos + 1;
        pos = line.find(' ', start);
        m.fields.emplace_back(line.substr(start, pos == std::string_view::npos ? pos : pos - start));
    }
    return m;
}

bool isPrintable(std::string_view line) {
    return std::all_of(line.begin(), line.end(),
                       [](char c) { return c >= 0x20 && c <= 0x7E; });
}

Parse parseInt(std::string_view s, int min, int max, int& out) {
    long long value = 0;
    const char* end = s.data() + s.size();
    auto [ptr, ec] = std::from_chars(s.data(), end, value);
    if (s.empty() || ec == std::errc::invalid_argument || ptr != end) return Parse::Malformed;
    if (ec == std::errc::result_out_of_range || value < min || value > max) return Parse::Invalid;
    out = static_cast<int>(value);
    return Parse::Ok;
}

Parse parseHex(std::string_view s, int radius, Game::Rules::Hex& out) {
    const std::size_t comma = s.find(',');
    if (comma == std::string_view::npos) return Parse::Malformed;

    // Rozsah intu stačí, mimo plochu to pozná až kontrola poloměru
    int q = 0;
    int r = 0;
    const Parse pq = parseInt(s.substr(0, comma), -1'000'000, 1'000'000, q);
    const Parse pr = parseInt(s.substr(comma + 1), -1'000'000, 1'000'000, r);
    if (pq == Parse::Malformed || pr == Parse::Malformed) return Parse::Malformed;
    if (pq == Parse::Invalid || pr == Parse::Invalid) return Parse::Invalid;

    const Game::Rules::Hex h{q, r};
    if (std::max({std::abs(h.q), std::abs(h.r), std::abs(h.s())}) > radius) return Parse::Invalid;
    out = h;
    return Parse::Ok;
}

bool isNick(std::string_view s) {
    if (s.empty() || s.size() > 16) return false;
    return std::all_of(s.begin(), s.end(), [](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')
               || c == '_' || c == '-';
    });
}

bool isDataHash(std::string_view s) {
    if (s.size() != 16) return false;
    return std::all_of(s.begin(), s.end(),
                       [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

} // namespace agon::protocol
