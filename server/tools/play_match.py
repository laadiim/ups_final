#!/usr/bin/env python3
"""Two scripted clients (alice, bob) play one whole match against agon-server over TCP.

Usage: play_match.py <port> [seed] [alice_log_file] [timeout_s] [nick_prefix]
The bots only send moves listed in OPTIONS. Exit 0 = both got MATCH_ENDED, no ERROR.
Note: an exact HP tie replays the round, so a match can run long (see CLAUDE.md).
"""
import random, select, socket, sys, time

HOST, PORT = "127.0.0.1", int(sys.argv[1])
SEED = int(sys.argv[2]) if len(sys.argv) > 2 else 1
TIMEOUT = float(sys.argv[4]) if len(sys.argv) > 4 else 120
PREFIX = sys.argv[5] if len(sys.argv) > 5 else ""
HASH = "0000000000000000"
rng = random.Random(SEED)


class Bot:
    def __init__(self, nick):
        self.nick = nick
        self.sock = socket.create_connection((HOST, PORT))
        self.buf = b""
        self.block = None
        self.seat = None
        self.ended = None
        self.errors = []
        self.fails = []
        self.counts = {}
        self.actions_this_turn = 0
        self.log = []

    def send(self, line):
        self.log.append(">> " + line)
        self.sock.sendall((line + "\n").encode())

    def lines(self):
        data = self.sock.recv(65536)
        if not data:
            raise EOFError(self.nick + ": server closed")
        self.buf += data
        while b"\n" in self.buf:
            raw, self.buf = self.buf.split(b"\n", 1)
            yield raw.decode().rstrip("\r")

    def handle(self, line):
        self.log.append("<< " + line)
        f = line.split(" ")
        cmd = f[0]
        self.counts[cmd] = self.counts.get(cmd, 0) + 1
        if self.block is not None:
            if cmd.endswith("_END"):
                kind, self.block = self.block, None
                if kind[0] == "OPTIONS":
                    self.act(kind[1], kind[2])
            else:
                self.block[2].append(f)
            return
        if cmd.endswith("_BEGIN"):
            self.block = (cmd[:-6], int(f[1]), [])
        elif cmd == "PING":
            self.send("PONG")
        elif cmd == "JOINED":
            self.seat = int(f[2])
            self.room = f[1]
        elif cmd == "PICK_TURN" and int(f[2]) == self.seat:
            self.send(f"PICK {f[1]} {rng.choice(f[3].split(';'))}")
        elif cmd == "OFFER":
            ups = f[4].split(";")
            for u in rng.sample(ups, int(f[2])):
                self.send(f"TAKE {f[1]} {u}")
        elif cmd == "TURN_STARTED":
            pass
        elif cmd == "EV" and f[1] == "turn_began" and int(f[2]) == self.seat:
            self.actions_this_turn = 0
        elif cmd == "ERROR":
            self.errors.append(line)
        elif cmd == "FAIL":
            self.fails.append(line)
        elif cmd == "MATCH_ENDED":
            self.ended = line
            self.send("LIST")

    def act(self, v, rows):
        opts = {r[0]: r[1:] for r in rows}
        lst = lambda s: [] if s == "-" else s.split(";")
        steps, slices = lst(opts["STEPS"][0]), lst(opts["SLICES"][0])
        ab_ok, ab_targets = opts["ABILITY"][0] == "1", lst(opts["ABILITY"][1])
        self.actions_this_turn += 1
        if self.actions_this_turn > 8:
            return self.send(f"END_TURN {v}")
        if slices:
            return self.send(f"STEP {v} {rng.choice(slices)}")
        if ab_ok and ab_targets and rng.random() < 0.3:
            return self.send(f"ABILITY {v} {rng.choice(ab_targets)}")
        if steps and rng.random() < 0.8:
            return self.send(f"STEP {v} {rng.choice(steps)}")
        self.send(f"END_TURN {v}")


a, b = Bot(PREFIX + "alice"), Bot(PREFIX + "bob")
a.send(f"HELLO 1 {HASH} {a.nick}")
a.send("CREATE")
a.room = None
while a.room is None:
    for line in a.lines():
        a.handle(line)
b.send(f"HELLO 1 {HASH} {b.nick}")
b.send(f"JOIN {a.room}")

bots = {a.sock: a, b.sock: b}
deadline = time.time() + TIMEOUT
after_end = None
while time.time() < deadline:
    r, _, _ = select.select(list(bots), [], [], 1)
    for s in r:
        bot = bots[s]
        for line in bot.lines():
            bot.handle(line)
    if a.ended and b.ended and after_end is None:
        after_end = time.time()
    if after_end and time.time() - after_end > 0.5:
        break

for bot in (a, b):
    print(f"== {bot.nick} seat {bot.seat}: {bot.ended}")
    print("   messages:", {k: v for k, v in sorted(bot.counts.items())
                           if k in ("ROUND_START", "ROUND_RESULT", "OFFER", "UPGRADE_TAKEN",
                                    "OK", "FAIL", "ERROR", "ROOMS", "OPPONENT_CHOOSING")})
    print("   errors:", bot.errors[:5])
    print("   fails:", bot.fails[:5])
    print("   last lines:", bot.log[-4:])
with open(sys.argv[3] if len(sys.argv) > 3 else "/dev/null", "w") as out:
    out.write("\n".join(a.log))
ok = a.ended and b.ended and not a.errors and not b.errors
print("RESULT:", "PASS" if ok else "FAIL")
sys.exit(0 if ok else 1)
