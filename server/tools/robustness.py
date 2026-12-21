#!/usr/bin/env python3
"""Robustness tests of agon-server over real TCP sockets (assignment: invalid input, outages).

Usage: robustness.py <path/to/agon-server> [--long] [-k substring]

Starts its own server on a free port for every scenario, so scenarios never affect each
other. --long also runs the scenarios that wait out the 60 s grace period.

Network loss is simulated with a small in-process TCP proxy instead of iptables (which
needs root): "drop" stops forwarding in both directions without closing anything, like
`iptables -j DROP`; "reject" resets both sides, like `-j REJECT --reject-with tcp-reset`.
"""
import os, random, re, select, socket, struct, subprocess, sys, threading, time, traceback

HASH = "0000000000000000"


# ---------------------------------------------------------------- server and clients

class Server:
    def __init__(self, binary, *args):
        s = socket.socket()
        s.bind(("127.0.0.1", 0))
        self.port = s.getsockname()[1]
        s.close()
        self.proc = subprocess.Popen(
            [binary, "--bind", "127.0.0.1", "--port", str(self.port), *args],
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        deadline = time.time() + 5
        while time.time() < deadline:
            try:
                socket.create_connection(("127.0.0.1", self.port), 0.2).close()
                return
            except OSError:
                time.sleep(0.05)
        raise RuntimeError("server did not start")

    def alive(self):
        return self.proc.poll() is None

    def stop(self):
        if self.alive():
            self.proc.terminate()
        try:
            out, _ = self.proc.communicate(timeout=10)
        except subprocess.TimeoutExpired:
            self.proc.kill()
            out, _ = self.proc.communicate()
        return self.proc.returncode, out


class Client:
    def __init__(self, port, nick=None, hello=True):
        self.nick = nick
        self.sock = socket.create_connection(("127.0.0.1", port), 5)
        self.buf = b""
        self.lines = []      # everything received, in order
        self.pos = 0         # first line not yet consumed by expect()
        self.closed = False
        self.seat = None
        self.v = None        # version of the last OPTIONS block
        self.options = None
        if hello:
            self.send(f"HELLO 1 {HASH} {nick}")
            self.welcome = self.expect(r"WELCOME")

    def send(self, line):
        self.sendraw((line + "\n").encode())

    def sendraw(self, data):
        self.sock.sendall(data)

    def pump(self, timeout):
        """Reads what arrives within `timeout`; answers PING."""
        end = time.time() + timeout
        while not self.closed:
            left = end - time.time()
            if left <= 0:
                return
            r, _, _ = select.select([self.sock], [], [], left)
            if not r:
                return
            try:
                data = self.sock.recv(65536)
            except (ConnectionResetError, OSError):
                data = b""
            if not data:
                self.closed = True
                return
            self.buf += data
            while b"\n" in self.buf:
                raw, self.buf = self.buf.split(b"\n", 1)
                line = raw.decode("ascii", "replace")
                self.lines.append(line)
                if line == "PING":
                    self.send("PONG")
                self._track(line)

    def _track(self, line):
        f = line.split(" ")
        if f[0] == "JOINED":
            self.seat = int(f[2])
        elif f[0] == "OPTIONS_BEGIN":
            self._opt = {"v": int(f[1])}
        elif f[0] in ("STEPS", "SLICES", "PHASES") and hasattr(self, "_opt"):
            self._opt[f[0]] = [] if f[1] == "-" else f[1].split(";")
        elif f[0] == "ABILITY" and hasattr(self, "_opt") and len(f) == 3:
            self._opt["ABILITY"] = (f[1] == "1", [] if f[2] == "-" else f[2].split(";"))
        elif f[0] == "OPTIONS_END" and hasattr(self, "_opt"):
            self.options, self.v = self._opt, self._opt["v"]

    def expect(self, pattern, timeout=5.0):
        """Waits for a line matching `pattern` (regex, from the start); returns it."""
        rx = re.compile(pattern)
        end = time.time() + timeout
        while True:
            while self.pos < len(self.lines):
                line = self.lines[self.pos]
                self.pos += 1
                if rx.match(line):
                    return line
            if self.closed:
                raise AssertionError(f"{self.nick}: closed while waiting for /{pattern}/; "
                                     f"last lines {self.lines[-6:]}")
            left = end - time.time()
            if left <= 0:
                raise AssertionError(f"{self.nick}: no /{pattern}/ within {timeout}s; "
                                     f"last lines {self.lines[-6:]}")
            self.pump(min(left, 0.2))

    def expect_none(self, pattern, seconds):
        """Asserts that no line matching `pattern` arrives within `seconds`."""
        start = len(self.lines)
        self.pump(seconds)
        rx = re.compile(pattern)
        bad = [l for l in self.lines[start:] if rx.match(l)]
        assert not bad, f"{self.nick}: unexpected {bad}"

    def expect_closed(self, timeout=5.0):
        end = time.time() + timeout
        while not self.closed and time.time() < end:
            self.pump(0.2)
        assert self.closed, f"{self.nick}: still open, last lines {self.lines[-4:]}"

    def request(self, line, reply=r"(OK|FAIL|ERROR|ROOMS|JOINED|LEFT|BYE)", timeout=5.0):
        """Sends a request and returns its direct reply."""
        self.pos = len(self.lines)
        self.send(line)
        return self.expect(reply, timeout)

    def kill(self):
        """The client process dies: the socket closes without QUIT."""
        try:
            self.sock.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("ii", 1, 0))
        except OSError:
            pass
        self.sock.close()
        self.closed = True


class Proxy:
    """TCP proxy between one client and the server, with switchable packet loss."""

    def __init__(self, server_port):
        self.lsock = socket.socket()
        self.lsock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.lsock.bind(("127.0.0.1", 0))
        self.lsock.listen(8)
        self.port = self.lsock.getsockname()[1]
        self.server_port = server_port
        self.mode = "pass"   # pass | drop
        self.pairs = []
        self.stop = False
        threading.Thread(target=self._run, daemon=True).start()

    def _run(self):
        socks = {}
        while not self.stop:
            rl = [self.lsock] + list(socks)
            try:
                r, _, _ = select.select(rl, [], [], 0.05)
            except (OSError, ValueError):
                return
            for s in r:
                if s is self.lsock:
                    try:
                        c, _ = self.lsock.accept()
                    except OSError:
                        return
                    u = socket.create_connection(("127.0.0.1", self.server_port))
                    socks[c], socks[u] = u, c
                    self.pairs.append((c, u))
                    continue
                if self.mode == "drop":
                    continue  # leave the bytes in the kernel buffers, deliver nothing
                try:
                    data = s.recv(65536)
                except OSError:
                    data = b""
                other = socks.get(s)
                if not data or other is None:
                    for x in (s, other):
                        if x in socks:
                            del socks[x]
                            try:
                                x.close()
                            except OSError:
                                pass
                    continue
                try:
                    other.sendall(data)
                except OSError:
                    pass

    def reject(self):
        """Resets every forwarded connection on both sides."""
        for pair in self.pairs:
            for s in pair:
                try:
                    s.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("ii", 1, 0))
                    s.close()
                except OSError:
                    pass

    def close(self):
        self.stop = True
        self.reject()
        self.lsock.close()


def game(port, a="alice", b="bob", pick=True, via=None):
    """Two clients in one room; returns them after both heroes are picked (or before)."""
    A = Client(port, a)
    A.request("CREATE", r"JOINED")
    rid = A.lines[-1].split()[1]
    B = Client(via or port, b)
    B.request(f"JOIN {rid}", r"JOINED")
    A.expect(r"PICK_TURN 0 0 ")
    B.expect(r"PICK_TURN 0 0 ")
    if pick:
        A.request("PICK 0 achilles", r"OK")
        line = B.expect(r"PICK_TURN \d+ 1 ")
        B.request(f"PICK {line.split()[1]} heracles", r"OK")
        A.expect(r"OPTIONS_END")   # seat 0 starts round 1
        B.expect(r"ROUND_START 1 0")
    return A, B


def first_step(c):
    return c.options["STEPS"][0]


# ---------------------------------------------------------------- scenarios

SCENARIOS = []


def scenario(long=False):
    def wrap(f):
        SCENARIOS.append((f.__name__, f, long))
        return f
    return wrap


@scenario()
def random_bytes_before_hello(srv):
    for seed in range(5):
        c = Client(srv.port, "x", hello=False)
        c.sendraw(random.Random(seed).randbytes(4096) + b"\n")
        c.expect_closed()
    # the server still works
    Client(srv.port, "alice").request("LIST", r"ROOMS -")


@scenario()
def random_bytes_after_hello(srv):
    c = Client(srv.port, "alice")
    c.sendraw(random.Random(1).randbytes(20000))
    c.expect(r"BYE PROTOCOL")
    c.expect_closed()
    Client(srv.port, "bob").request("LIST", r"ROOMS -")


@scenario()
def random_bytes_mid_game(srv):
    A, B = game(srv.port)
    B.sendraw(random.Random(2).randbytes(5000))
    B.expect_closed()
    # garbage is treated as a lost connection: the opponent is told, the game pauses
    A.expect(r"OPPONENT_STATUS 1 offline 60")
    A.request(f"STEP {A.v} {first_step(A)}", r"FAIL PAUSED")
    B2 = Client(srv.port, "bob")
    assert B2.welcome == "WELCOME game 1 1", B2.lines[:3]
    B2.expect(r"SNAPSHOT_END")
    A.expect(r"OPPONENT_STATUS 1 online")
    A.expect(r"OPTIONS_END")
    A.request(f"STEP {A.v} {first_step(A)}", r"OK")


@scenario()
def printable_garbage_lines(srv):
    c = Client(srv.port, "alice")
    for line, want in [("blah", "ERROR UNKNOWN_COMMAND"), ("list", "ERROR UNKNOWN_COMMAND"),
                       ("CREATE now please", "ERROR MALFORMED")]:
        r = c.request(line, r"ERROR")
        assert r == want, f"{line!r} -> {r!r}"
    c.expect(r"BYE PROTOCOL")   # the third strike
    c.expect_closed()


@scenario()
def well_formed_nonsense(srv):
    A, B = game(srv.port)
    cases = [
        (A, f"STEP {A.v} 99,99", "ERROR INVALID_VALUE"),       # off the board
        (A, f"STEP {A.v} 1,1,1", "ERROR MALFORMED"),
        (B, f"PICK {A.v} zeus", "ERROR INVALID_VALUE"),        # unknown hero id
        (B, "TAKE 5 excalibur", "ERROR INVALID_VALUE"),        # unknown upgrade id
        (B, f"ABILITY {A.v} -5,0", "ERROR"),                  # third strike for B
    ]
    for who, line, want in cases:
        r = who.request(line)
        assert re.match(want, r), f"{line!r} -> {r!r}"
    B.expect(r"BYE PROTOCOL")
    B.expect_closed()
    A.expect(r"OPPONENT_STATUS 1 offline")    # a protocol kick is an outage
    for line, want in [("JOIN -1", "ERROR INVALID_VALUE"), ("JOIN 999999", "FAIL NO_SUCH_ROOM"),
                       ("JOIN 99999999999999999999", "ERROR INVALID_VALUE")]:
        r = Client(srv.port, "carol").request(line)
        assert r == want, f"{line!r} -> {r!r}"
    # A had two strikes; a third ends the connection
    A.request(f"STEP {A.v} 0,99", r"ERROR")
    A.expect(r"BYE PROTOCOL")
    A.expect_closed()


@scenario()
def wrong_state(srv):
    c = Client(srv.port, "alice")
    for line, want in [("STEP 0 0,0", "ERROR BAD_STATE"), ("LEAVE", "ERROR BAD_STATE")]:
        r = c.request(line)
        assert r == want, f"{line} -> {r}"
    A, B = game(srv.port, "carol", "dave")
    for who, line, want in [(A, "LIST", "ERROR BAD_STATE"), (B, "CREATE", "ERROR BAD_STATE"),
                            (B, f"HELLO 1 {HASH} dave", "ERROR BAD_STATE")]:
        r = who.request(line)
        assert r == want, f"{line} -> {r}"


@scenario()
def rule_violations(srv):
    A, B = game(srv.port)
    r = B.request(f"STEP {A.v} {first_step(A)}")     # not B's turn
    assert r == "ERROR NOT_YOUR_TURN", r
    r = A.request(f"STEP {A.v} 0,0")                 # not adjacent (start is far away)
    assert r == "ERROR ILLEGAL_STEP", r
    r = A.request(f"PHASE {A.v} 0,0")                # Achilles cannot phase
    assert r.startswith("ERROR"), r
    r = A.request(f"STEP {A.v - 1} {first_step(A)}")  # stale version: no strike
    assert r == "FAIL STALE", r
    r = A.request(f"STEP {A.v} {first_step(A)}")
    assert r == "OK", r


@scenario()
def framing(srv):
    c = Client(srv.port, "alice")
    for ch in b"LIST\r\n":                           # one byte at a time, CRLF
        c.sendraw(bytes([ch]))
        time.sleep(0.01)
    c.expect(r"ROOMS -")
    c.send("")                                       # empty line: ignored, no reply
    c.expect_none(r"(ERROR|FAIL)", 0.5)
    c.sendraw(b"LIST\nLIST\n")                       # two in one packet
    c.expect(r"ROOMS")
    c.expect(r"ROOMS")
    c.sendraw(b"A" * 2000 + b"\n")                   # over 1024 bytes
    c.expect(r"BYE PROTOCOL")
    c.expect_closed()
    d = Client(srv.port, "bob")
    d.sendraw(b"LI\x01ST\n")                         # non-printable byte
    d.expect(r"BYE PROTOCOL")
    e = Client(srv.port, "carol")
    e.sendraw(b"A" * 5000)                           # long line without a newline
    e.expect(r"BYE PROTOCOL")


@scenario()
def hello_variants(srv):
    for line, want in [(f"HELLO 2 {HASH} a", r"FAIL VERSION_MISMATCH 1"),
                       ("HELLO 1 ffffffffffffffff a", r"FAIL DATA_MISMATCH"),
                       (f"HELLO 1 {HASH} bad.nick", r"BYE PROTOCOL"),
                       (f"HELLO 1 {HASH} " + "n" * 17, r"BYE PROTOCOL"),
                       ("LIST", r"BYE PROTOCOL")]:
        c = Client(srv.port, "x", hello=False)
        c.send(line)
        c.expect(want)
        c.expect_closed()
    c = Client(srv.port, "x", hello=False)       # no HELLO at all
    c.expect(r"BYE TIMEOUT", timeout=8)


@scenario()
def limits(srv):
    pass  # replaced per-server below (needs its own limits)


@scenario()
def idle_ping(srv):
    c = Client(srv.port, "alice")
    c.expect(r"PING", timeout=7)
    c.expect(r"PING", timeout=7)
    assert all(l in ("PING", "WELCOME lobby") for l in c.lines), c.lines


@scenario()
def silent_client_times_out(srv):
    c = Client(srv.port, "alice")
    t = time.time()
    # do not answer PING: read raw without pump()
    c.sock.settimeout(25)
    data = b""
    while b"BYE TIMEOUT" not in data:
        chunk = c.sock.recv(4096)
        if not chunk:
            break
        data += chunk
    took = time.time() - t
    assert b"BYE TIMEOUT" in data and 14 <= took <= 17, (data, took)


@scenario()
def kill_and_resume(srv):
    A, B = game(srv.port)
    A.request(f"STEP {A.v} {first_step(A)}", r"OK")
    A.expect(r"OPTIONS_END")
    B.kill()                                          # kill -9 of the client
    A.expect(r"OPPONENT_STATUS 1 offline 60")
    r = A.request(f"END_TURN {A.v}")
    assert r == "FAIL PAUSED", r
    time.sleep(2)
    B2 = Client(srv.port, "bob")
    assert B2.welcome == "WELCOME game 1 1", B2.lines[:3]
    B2.expect(r"SNAPSHOT_END")
    B2.expect_none(r"OPTIONS_BEGIN", 0.5)             # not B's turn
    A.expect(r"OPPONENT_STATUS 1 online")
    A.expect(r"OPTIONS_END")
    A.request(f"END_TURN {A.v}", r"OK")
    B2.expect(r"OPTIONS_END")
    B2.request(f"END_TURN {B2.v}", r"OK")


@scenario()
def resume_during_hero_select_and_takeover(srv):
    A, B = game(srv.port, pick=False)
    A.kill()
    B.expect(r"OPPONENT_STATUS 0 offline")
    r = B.request("PICK 0 achilles")
    assert r in ("FAIL PAUSED", "ERROR NOT_YOUR_TURN"), r
    A2 = Client(srv.port, "alice")
    assert A2.welcome == "WELCOME game 1 0", A2.lines[:3]
    A2.expect(r"PLAYER 1 bob")
    A2.expect(r"PICK_TURN 0 0 ")
    B.expect(r"OPPONENT_STATUS 0 online")
    # takeover while the old connection is alive: the old one gets BYE REPLACED
    A3 = Client(srv.port, "alice")
    A2.expect(r"BYE REPLACED")
    A2.expect_closed()
    A3.expect(r"PICK_TURN 0 0 ")
    B.expect_none(r"OPPONENT_STATUS", 0.5)            # takeover is not an outage
    A3.request("PICK 0 achilles", r"OK")


@scenario()
def short_loss_drop(srv):
    """Like iptables DROP for ~5 s: nothing arrives, the server keeps waiting (< 15 s)."""
    px = Proxy(srv.port)
    A, B = game(srv.port, via=px.port)
    px.mode = "drop"
    time.sleep(5)
    px.mode = "pass"
    # B's connection survived; the game was never paused
    A.expect_none(r"OPPONENT_STATUS", 0.5)
    A.request(f"END_TURN {A.v}", r"OK")
    B.expect(r"OPTIONS_END")
    B.request(f"END_TURN {B.v}", r"OK")
    px.close()


@scenario()
def loss_drop_beyond_timeout_then_reconnect(srv):
    """DROP for > 15 s: the server times the connection out, the client reconnects."""
    px = Proxy(srv.port)
    A, B = game(srv.port, via=px.port)
    px.mode = "drop"
    A.expect(r"OPPONENT_STATUS 1 offline 60", timeout=20)
    px.close()                                        # the client gives up on that socket
    B2 = Client(srv.port, "bob")
    assert B2.welcome == "WELCOME game 1 1", B2.lines[:3]
    A.expect(r"OPPONENT_STATUS 1 online")
    A.request(f"END_TURN {A.v}", r"OK")


@scenario()
def loss_reject(srv):
    """Like iptables REJECT: both sides see a reset; the client reconnects."""
    px = Proxy(srv.port)
    A, B = game(srv.port, via=px.port)
    px.reject()
    A.expect(r"OPPONENT_STATUS 1 offline 60")
    B2 = Client(px.port, "bob")
    B2.expect(r"SNAPSHOT_END")
    A.expect(r"OPPONENT_STATUS 1 online")
    px.close()


@scenario(long=True)
def long_outage_forfeit(srv):
    A, B = game(srv.port)
    B.kill()
    A.expect(r"OPPONENT_STATUS 1 offline 60")
    A.expect(r"OPPONENT_STATUS 1 gone", timeout=65)
    A.expect(r"MATCH_ENDED 0 0 0 forfeit")
    A.request("LIST", r"ROOMS -")                     # back in the lobby, room gone
    B2 = Client(srv.port, "bob")
    assert B2.welcome == "WELCOME lobby", B2.lines[:3]   # removed from the game
    # both can play again
    A.request("CREATE", r"JOINED 2 0")
    B2.request("JOIN 2", r"JOINED 2 1")


@scenario(long=True)
def both_offline(srv):
    A, B = game(srv.port)
    A.kill()
    B.expect(r"OPPONENT_STATUS 0 offline")
    time.sleep(1)
    B.kill()
    time.sleep(62)
    A2 = Client(srv.port, "alice")
    B2 = Client(srv.port, "bob")
    assert A2.welcome == "WELCOME lobby" and B2.welcome == "WELCOME lobby", (A2.lines, B2.lines)
    A2.request("LIST", r"ROOMS -")


@scenario()
def disconnect_in_waiting_room(srv):
    A = Client(srv.port, "alice")
    A.request("CREATE", r"JOINED 1 0")
    A.kill()
    time.sleep(0.3)
    C = Client(srv.port, "carol")
    C.request("LIST", r"ROOMS -")
    C.request("JOIN 1", r"FAIL NO_SUCH_ROOM")


@scenario()
def leave_and_quit_mid_game(srv):
    A, B = game(srv.port)
    A.request("LEAVE", r"LEFT")
    A.expect(r"MATCH_ENDED 1 0 0 forfeit")
    B.expect(r"MATCH_ENDED 1 0 0 forfeit")
    A.request("LIST", r"ROOMS -")
    B.request("CREATE", r"JOINED")
    A.request(f"JOIN {B.lines[-1].split()[1]}", r"JOINED")
    B.expect(r"PICK_TURN")
    B.request("QUIT", r"BYE QUIT")
    A.expect(r"MATCH_ENDED 1 0 0 forfeit")    # alice is seat 1 in this room
    B.expect_closed()


@scenario()
def parallel_rooms(srv):
    """Many rooms at once: actions in one never reach another."""
    pairs = [game(srv.port, f"a{i}", f"b{i}") for i in range(8)]
    for A, B in pairs:
        A.request(f"END_TURN {A.v}", r"OK")
    for A, B in pairs:
        B.expect(r"OPTIONS_END")
        B.request(f"END_TURN {B.v}", r"OK")
    for A, B in pairs:
        A.expect(r"OPTIONS_END")
        names = {l.split()[2] for l in A.lines + B.lines if l.startswith("PLAYER ")}
        assert names == {A.nick, B.nick}, names


def limits_test(binary):
    srv = Server(binary, "--max-players", "3", "--max-rooms", "1")
    try:
        a, b, c = (Client(srv.port, n) for n in "abc")
        d = Client(srv.port, "d", hello=False)
        d.send(f"HELLO 1 {HASH} d")
        d.expect(r"FAIL SERVER_FULL")
        d.expect_closed()
        a.request("CREATE", r"JOINED 1 0")
        b.request("CREATE", r"FAIL ROOM_LIMIT")
        c2 = Client(srv.port, "c")       # resuming player is not refused when full
        assert srv.alive()
    finally:
        code, out = srv.stop()
    check_exit(code, out)


def check_exit(code, out):
    bad = [l for l in out.splitlines() if "ERROR: AddressSanitizer" in l or "runtime error" in l
           or "LeakSanitizer" in l]
    assert not bad, "sanitizer: " + "\n".join(bad[:5])
    assert code == 0, f"server exit code {code}\n{out[-2000:]}"


def main():
    binary = sys.argv[1]
    run_long = "--long" in sys.argv
    only = sys.argv[sys.argv.index("-k") + 1] if "-k" in sys.argv else None
    failed = 0
    for name, f, long in SCENARIOS:
        if (long and not run_long) or (only and only not in name):
            continue
        if name == "limits":
            f = None
        t = time.time()
        try:
            if f is None:
                limits_test(binary)
            else:
                srv = Server(binary)
                try:
                    f(srv)
                    assert srv.alive(), "server died"
                finally:
                    code, out = srv.stop()
                check_exit(code, out)
            print(f"PASS {name} ({time.time() - t:.1f}s)", flush=True)
        except Exception as e:
            failed += 1
            print(f"FAIL {name}: {e}", flush=True)
            traceback.print_exc(limit=2)
    print("all passed" if not failed else f"{failed} failed")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
