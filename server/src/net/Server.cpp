#include "net/Server.hpp"

#include "log/Log.hpp"
#include "protocol/Message.hpp"
#include "session/Player.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>

namespace agon::net {

namespace {

/// Kolik neodeslaných dat snese jeden klient, než ho server odpojí (nečte)
constexpr std::size_t kMaxOutput = 256 * 1024;

/// Nejdéle, co smyčka spí, i když nic nečeká (kvůli pingům a timeoutům)
constexpr int kMaxPollMs = 500;

bool setNonBlocking(int fd) {
    const int flags = fcntl(fd, F_GETFL, 0);
    return flags >= 0 && fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
}

std::string errnoText() { return std::strerror(errno); }

} // namespace

Server::Server(const Config& config, lobby::Lobby& lobby) : config_(config), lobby_(lobby) {}

Server::~Server() {
    for (auto& c : conns_)
        if (c->fd >= 0) ::close(c->fd);
    if (listenFd_ >= 0) ::close(listenFd_);
}

bool Server::listen(std::string& error) {
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(config_.port);
    const std::string bind = config_.local ? "127.0.0.1" : config_.bind;
    if (inet_pton(AF_INET, bind.c_str(), &addr.sin_addr) != 1) {
        error = "neplatná adresa: " + bind;
        return false;
    }

    listenFd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listenFd_ < 0) {
        error = "socket: " + errnoText();
        return false;
    }
    const int yes = 1;
    setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);

    if (::bind(listenFd_, reinterpret_cast<sockaddr*>(&addr), sizeof addr) < 0) {
        error = "bind " + bind + ":" + std::to_string(config_.port) + ": " + errnoText();
        return false;
    }
    if (::listen(listenFd_, 16) < 0 || !setNonBlocking(listenFd_)) {
        error = "listen: " + errnoText();
        return false;
    }

    socklen_t len = sizeof addr;
    getsockname(listenFd_, reinterpret_cast<sockaddr*>(&addr), &len);
    port_ = ntohs(addr.sin_port);
    return true;
}

void Server::run(const volatile std::sig_atomic_t& stop) {
    std::vector<pollfd> fds;
    while (!stop) {
        fds.clear();
        fds.push_back({listenFd_, POLLIN, 0});
        for (auto& c : conns_)
            fds.push_back({c->fd, static_cast<short>(POLLIN | (c->out.empty() ? 0 : POLLOUT)), 0});

        int timeout = kMaxPollMs;
        if (auto deadline = lobby_.nextDeadline()) {
            const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                *deadline - Clock::now()).count();
            timeout = static_cast<int>(std::clamp<long long>(ms + 1, 0, kMaxPollMs));
        }

        if (::poll(fds.data(), fds.size(), timeout) < 0) {
            if (errno == EINTR) continue;
            log::error("poll: " + errnoText());
            break;
        }
        const Clock::time_point now = Clock::now();

        // conns_ se během průchodu nemění: nová spojení se přidají až na konci a
        // zavřená se odstraní v closeFinished()
        const std::size_t count = conns_.size();
        for (std::size_t i = 0; i < count; ++i) {
            Connection& conn = *conns_[i];
            const short ev = fds[i + 1].revents;
            if (ev & (POLLIN | POLLHUP | POLLERR)) readFrom(conn, now);
            if (!conn.dead && (ev & POLLOUT)) writeTo(conn, now);
        }
        if (fds[0].revents & POLLIN) acceptAll(now);

        checkTimers(now);
        lobby_.tick(now);
        closeFinished(now);
    }
    closeAll();
}

void Server::acceptAll(Clock::time_point now) {
    for (;;) {
        sockaddr_in addr{};
        socklen_t len = sizeof addr;
        const int fd = ::accept(listenFd_, reinterpret_cast<sockaddr*>(&addr), &len);
        if (fd < 0) {
            if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
                log::warn("accept: " + errnoText());
            return;
        }
        // Spojení před HELLO se do limitu hráčů nepočítají, ale nesmí jich být neomezeně
        const std::size_t limit = static_cast<std::size_t>(config_.maxPlayers) + 32;
        if (conns_.size() >= limit || !setNonBlocking(fd)) {
            ::close(fd);
            continue;
        }
        auto conn = std::make_unique<Connection>();
        conn->fd = fd;
        conn->connectedAt = conn->lastRecv = conn->lastSend = now;
        char ip[INET_ADDRSTRLEN] = "?";
        inet_ntop(AF_INET, &addr.sin_addr, ip, sizeof ip);
        conn->peer = std::string(ip) + ":" + std::to_string(ntohs(addr.sin_port));
        log::debug("nové spojení z " + conn->peer);
        conns_.push_back(std::move(conn));
    }
}

void Server::readFrom(Connection& conn, Clock::time_point now) {
    if (conn.closing) return;
    char buf[4096];
    const ssize_t n = ::recv(conn.fd, buf, sizeof buf, 0);
    if (n == 0 || (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)) {
        conn.dead = true;
        return;
    }
    if (n < 0) return;

    conn.lastRecv = now;
    conn.in.append(buf, static_cast<std::size_t>(n));

    std::size_t start = 0;
    for (std::size_t nl; !conn.closing && (nl = conn.in.find('\n', start)) != std::string::npos;
         start = nl + 1) {
        std::string_view line(conn.in.data() + start, nl - start);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        lobby_.onLine(conn, line, now);
    }
    conn.in.erase(0, start);

    // Zbytek bez konce řádku už je delší, než smí být celý řádek (§1)
    if (!conn.closing && conn.in.size() >= protocol::kMaxLine) {
        log::warn(session::describe(conn) + ": BYE PROTOCOL, příliš dlouhý řádek");
        conn.bye("PROTOCOL");
    }
}

void Server::writeTo(Connection& conn, Clock::time_point now) {
    if (conn.out.empty()) return;
    const ssize_t n = ::send(conn.fd, conn.out.data(), conn.out.size(), MSG_NOSIGNAL);
    if (n < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) conn.dead = true;
        return;
    }
    conn.out.erase(0, static_cast<std::size_t>(n));
    conn.lastSend = now;
}

void Server::checkTimers(Clock::time_point now) {
    for (auto& c : conns_) {
        if (c->closing || c->dead) continue;
        if (!c->player && now - c->connectedAt >= kHelloTimeout) {
            log::warn(session::describe(*c) + ": BYE TIMEOUT, chybí HELLO");
            c->bye("TIMEOUT");
        } else if (now - c->lastRecv >= kSilenceTimeout) {
            log::warn(session::describe(*c) + ": BYE TIMEOUT, bez odezvy");
            c->bye("TIMEOUT");
        } else if (c->player && c->out.empty() && now - c->lastSend >= kPingAfter) {
            c->send("PING");
        }
        if (c->out.size() > kMaxOutput) c->dead = true;
    }
}

void Server::closeFinished(Clock::time_point now) {
    for (auto it = conns_.begin(); it != conns_.end();) {
        Connection& c = **it;
        if (!c.closing && !c.dead) {
            ++it;
            continue;
        }
        if (!c.dead) writeTo(c, now); // BYE se zkusí doručit, ale nečeká se na něj
        lobby_.onDisconnect(c, now);
        ::shutdown(c.fd, SHUT_RDWR);
        ::close(c.fd);
        it = conns_.erase(it);
    }
}

void Server::closeAll() {
    for (auto& c : conns_) c->bye("SHUTDOWN");
    closeFinished(Clock::now());
}

} // namespace agon::net
