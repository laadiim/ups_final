using System.Net;
using System.Net.Sockets;
using System.Text;
using Agon.Net;

// Testy síťové vrstvy klienta (src/Net) bez Godotu.
//
//   dotnet run --project tests                         jednotkové testy a testy s falešným serverem
//   dotnet run --project tests -- bot <port> [zápasy] [host]
//                                                      dva klienti (Session) hrají proti skutečnému serveru

namespace Agon.Tests;

internal static class Program
{
    private static int _failed;
    private static int _passed;

    private static int Main(string[] args)
    {
        if (args.Length >= 2 && args[0] == "bot")
            return Bots.Run(args.Length > 3 ? args[3] : "127.0.0.1", int.Parse(args[1]),
                args.Length > 2 ? int.Parse(args[2]) : 1);

        Run("framer: řádky, \\r\\n, prázdné řádky", FramerSplits);
        Run("framer: dlouhý řádek", FramerTooLong);
        Run("framer: netisknutelný znak", FramerBinary);
        Run("fields: čísla a pole", FieldsParse);
        Run("message: dvojitá mezera", MessageDoubleSpace);
        Run("blok: cizí řádek uvnitř", BlockForeignLine);
        Run("model: platný SNAPSHOT", SnapshotValid);
        Run("model: SNAPSHOT se špatnou délkou terénu", SnapshotBadTerrain);
        Run("model: EVENTS a OPTIONS", EventsAndOptions);
        Run("model: OPTIONS mimo plochu", OptionsOffBoard);
        Run("model: náraz do okraje plochy", SlamIntoEdge);
        Run("vstupy uživatele", InputValidation);
        Run("falešný server: přihlášení a lobby", FakeLobby);
        Run("falešný server: náhodná data", FakeGarbage);
        Run("falešný server: zpráva ve špatném stavu", FakeWrongState);
        Run("falešný server: výpadek a obnova", FakeReconnect);
        Run("falešný server: ticho 15 s", FakeSilence);
        Run("falešný server: nelze se připojit 70 s", FakeGiveUp);

        Console.WriteLine($"\n{_passed} prošlo, {_failed} selhalo");
        return _failed == 0 ? 0 : 1;
    }

    private static void Run(string name, Action test)
    {
        try
        {
            test();
            _passed++;
            Console.WriteLine($"ok    {name}");
        }
        catch (Exception e)
        {
            _failed++;
            Console.WriteLine($"FAIL  {name}: {e.Message}");
        }
    }

    private static void Check(bool condition, string what)
    {
        if (!condition) throw new Exception(what);
    }

    private static void Throws(Action a, string what)
    {
        try
        {
            a();
        }
        catch (ProtocolException)
        {
            return;
        }
        throw new Exception($"čekána ProtocolException: {what}");
    }

    // ---- Jednotkové testy ----

    private static void FramerSplits()
    {
        var f = new LineFramer();
        var a = f.Feed(Encoding.ASCII.GetBytes("PING\nROO"));
        var b = f.Feed(Encoding.ASCII.GetBytes("MS -\r\n\nOK\n"));
        Check(a.SequenceEqual(["PING"]), "první část");
        Check(b.SequenceEqual(["ROOMS -", "OK"]), string.Join("|", b));
    }

    private static void FramerTooLong()
    {
        var f = new LineFramer();
        f.Feed(Encoding.ASCII.GetBytes(new string('A', 1023) + "\n")); // 1024 B i s '\n' je ještě v pořádku
        Throws(() => f.Feed(Encoding.ASCII.GetBytes(new string('A', 1024))), "1025. bajt");
    }

    private static void FramerBinary()
    {
        Throws(() => new LineFramer().Feed([0x50, 0x00, 0x0a]), "nulový bajt");
        Throws(() => new LineFramer().Feed([0xff]), "bajt 0xff");
        Throws(() => new LineFramer().Feed(Encoding.ASCII.GetBytes("A\rB\n")), "\\r uprostřed");
    }

    private static void FieldsParse()
    {
        Check(Fields.Int("-3") == -3, "-3");
        Throws(() => Fields.Int("+3"), "+3");
        Throws(() => Fields.Int("99999999999"), "přetečení");
        Throws(() => Fields.Int(""), "prázdné");
        Check(Fields.Hex("-4,4", 4) == new Hex(-4, 4), "hex");
        Throws(() => Fields.Hex("5,0", 4), "mimo plochu");
        Throws(() => Fields.Hex("1,2,3", 4), "tři souřadnice");
        Check(Fields.HexList("-", 4).Count == 0, "prázdný seznam");
        Check(Fields.HexList("1,0;0,1", 4).Count == 2, "seznam");
        Throws(() => Fields.HeroId("zeus"), "neznámý hrdina");
        Check(Fields.IsNick("laadim") && !Fields.IsNick("a b") && !Fields.IsNick(new string('a', 17)), "nick");
    }

    private static void MessageDoubleSpace()
    {
        Throws(() => Message.Parse("JOINED  1 0"), "dvojitá mezera");
        Throws(() => Message.Parse("joined 1 0"), "malá písmena");
        Check(Message.Parse("JOINED 1 0").Fields.Length == 2, "pole");
    }

    private static void BlockForeignLine()
    {
        var b = new BlockAssembler();
        b.Feed(Message.Parse("EVENTS_BEGIN 3"));
        Throws(() => b.Feed(Message.Parse("PING")), "PING v bloku");
        var c = new BlockAssembler();
        Throws(() => c.Feed(Message.Parse("FOO_BEGIN 1")), "neznámý blok");
    }

    private static readonly string[] Snapshot =
    [
        "SNAPSHOT_BEGIN 5",
        "MATCH 1 0 0 3 playing",
        "PLAYER 0 alice online",
        "PLAYER 1 bob online",
        "BOARD 2 2 " + new string('.', 9) + "o" + new string('.', 9),
        "TURN 1 0 0 2 0 17",
        "HERO 0 achilles -2,1 10 10 3 3 0 3 4 heel 0 -",
        "HERO 1 heracles 2,-1 12 12 0 3 0 4 1 - 0 vigor;vigor",
        "SHRINE 0,-2 -",
        "SNAPSHOT_END",
    ];

    private static GameModel Feed(GameModel model, IEnumerable<string> lines)
    {
        var asm = new BlockAssembler();
        foreach (var line in lines)
        {
            if (asm.Feed(Message.Parse(line)) is not Block block) continue;
            switch (block.Name)
            {
                case "SNAPSHOT": model.ApplySnapshot(block); break;
                case "EVENTS": model.ApplyEvents(block); break;
                case "OPTIONS": model.ApplyOptions(block); break;
            }
        }
        return model;
    }

    private static void SnapshotValid()
    {
        var m = Feed(new GameModel(1, 0), Snapshot);
        Check(m.HasSnapshot && m.Radius == 2 && m.Terrain[new Hex(0, 0)] == 'o', "plocha");
        Check(m.Heroes[1].Upgrades.Count == 2 && m.Heroes[0].Parity == "heel", "hrdinové");
        Check(m.Shrines.ContainsKey(new Hex(0, -2)), "svatyně");
        Check(m.MyTurn, "na tahu");
    }

    private static void SnapshotBadTerrain()
    {
        var bad = Snapshot.Select(l => l.StartsWith("BOARD") ? "BOARD 2 2 ......" : l);
        Throws(() => Feed(new GameModel(1, 0), bad), "krátký terén");
        var swapped = Snapshot.Select(l => l == "PLAYER 0 alice online" ? "PLAYER 1 alice online" : l);
        Throws(() => Feed(new GameModel(1, 0), swapped), "pořadí hráčů");
    }

    private static void EventsAndOptions()
    {
        var m = Feed(new GameModel(1, 0), Snapshot.Concat(
        [
            "EVENTS_BEGIN 6",
            "EV stepped 0 -2,1 -1,1 1",
            "EV damaged 1 1 0 1 11",
            "EVENTS_END",
            "OPTIONS_BEGIN 6",
            "STEPS -1,2;0,1",
            "SLICES 0,1",
            "PREVIEW 0,1 1 0 0 2,0",
            "PHASES -",
            "ABILITY 1 0,1",
            "OPTIONS_END",
        ]));
        Check(m.Heroes[0].Position == new Hex(-1, 1) && m.Heroes[0].Mp == 2, "krok");
        Check(m.Heroes[1].Hp == 11, "poškození");
        Check(m.Options is { Version: 6 } o && o.Slices.Contains(new Hex(0, 1)) && o.AbilityUsable, "možnosti");
    }

    private static void OptionsOffBoard()
    {
        Throws(() => Feed(new GameModel(1, 0), Snapshot.Concat(
        [
            "OPTIONS_BEGIN 6", "STEPS 3,0", "SLICES -", "PHASES -", "ABILITY 0 -", "OPTIONS_END",
        ])), "krok mimo plochu");
        Throws(() => Feed(new GameModel(1, 1), Snapshot.Concat(
        [
            "OPTIONS_BEGIN 6", "STEPS -", "SLICES -", "PHASES -", "ABILITY 0 -", "OPTIONS_END",
        ])), "OPTIONS pro hráče, který není na tahu");
        Throws(() => Feed(new GameModel(1, 0), Snapshot.Concat(
        [
            "EVENTS_BEGIN 2", "EV turn_ended 0 1", "EVENTS_END",
        ])), "klesající verze");
    }

    private static void SlamIntoEdge()
    {
        // Pole překážky u okraje leží o prstenec za plochou (§9.2); dál už ne
        var m = Feed(new GameModel(1, 0), Snapshot.Concat(["EVENTS_BEGIN 6", "EV slammed 1 3,-1 1", "EVENTS_END"]));
        Check(m.Version == 6, "náraz přijat");
        Throws(() => Feed(new GameModel(1, 0), Snapshot.Concat(["EVENTS_BEGIN 6", "EV slammed 1 4,-1 1", "EVENTS_END"])),
            "náraz dva prstence za okrajem");
        Throws(() => Feed(new GameModel(1, 0), Snapshot.Concat(["EVENTS_BEGIN 6", "EV pushed 1 2,-1 3,-1 1", "EVENTS_END"])),
            "odhoz mimo plochu");
    }

    private static void InputValidation()
    {
        Check(Session.ValidateInput("127.0.0.1", "4242", "laadim", out int p) is null && p == 4242, "platné");
        Check(Session.ValidateInput("ups.example.cz", "1", "a_b-c", out _) is null, "jméno počítače");
        Check(Session.ValidateInput("", "4242", "x", out _) is not null, "prázdná adresa");
        Check(Session.ValidateInput("a b", "4242", "x", out _) is not null, "mezera v adrese");
        Check(Session.ValidateInput("::1", "70000", "x", out _) is not null, "port");
        Check(Session.ValidateInput("::1", "abc", "x", out _) is not null, "port text");
        Check(Session.ValidateInput("::1", "1", "nick s mezerou", out _) is not null, "nick");
    }

    // ---- Falešný server ----

    /// <summary>Jednoduchý server na náhodném portu: přijímá spojení a čte/píše řádky.</summary>
    private sealed class FakeServer : IDisposable
    {
        private readonly TcpListener _listener = new(IPAddress.Loopback, 0);
        public int Port { get; }
        public TcpClient? Client { get; private set; }
        private StreamReader? _reader;

        public FakeServer()
        {
            _listener.Start();
            Port = ((IPEndPoint)_listener.LocalEndpoint).Port;
        }

        public void Accept(Session s, Func<bool>? until = null)
        {
            var task = _listener.AcceptTcpClientAsync();
            Pump(s, () => task.IsCompleted);
            Client = task.Result;
            _reader = new StreamReader(Client.GetStream(), Encoding.ASCII);
        }

        public string ReadLine(Session s)
        {
            var task = _reader!.ReadLineAsync();
            Pump(s, () => task.IsCompleted);
            return task.Result ?? throw new Exception("klient zavřel spojení");
        }

        public void Write(string text)
        {
            var data = Encoding.ASCII.GetBytes(text);
            Client!.GetStream().Write(data);
        }

        public void Write(byte[] data) => Client!.GetStream().Write(data);

        public void Drop()
        {
            Client?.Close();
            Client = null;
        }

        public void Stop() => _listener.Stop();

        public void Dispose()
        {
            Client?.Close();
            _listener.Stop();
        }
    }

    /// <summary>Volá Poll, dokud neplatí podmínka (nejdéle 5 s skutečného času).</summary>
    private static void Pump(Session s, Func<bool> until, double seconds = 5)
    {
        var end = DateTime.UtcNow.AddSeconds(seconds);
        while (!until())
        {
            if (DateTime.UtcNow > end) throw new Exception("vypršel čas testu");
            s.Poll();
            Thread.Sleep(2);
        }
        s.Poll();
    }

    private static (Session, FakeServer, Func<double>, Action<double>) Connected()
    {
        double now = 0;
        var s = new Session(() => now) { Log = _ => { } };
        var server = new FakeServer();
        s.Connect("127.0.0.1", server.Port, "tester");
        server.Accept(s);
        Check(server.ReadLine(s) == $"HELLO 1 {Catalog.DataHash} tester", "HELLO");
        return (s, server, () => now, t => now = t);
    }

    private static void FakeLobby()
    {
        var (s, server, _, _) = Connected();
        using var _s = server;
        server.Write("WELCOME lobby\n");
        Check(server.ReadLine(s) == "LIST", "LIST po přihlášení");
        server.Write("ROOMS 3,1,waiting,pepa;5,2,playing,jana\nPING\n");
        Check(server.ReadLine(s) == "PONG", "PONG");
        Check(s.Online && s.Rooms.Count == 2 && s.Rooms[0].Creator == "pepa", "seznam místností");
        s.JoinRoom(3);
        Check(server.ReadLine(s) == "JOIN 3", "JOIN");
        server.Write("JOINED 3 1\nPLAYER 0 pepa online\nPLAYER 1 tester online\nPICK_TURN 0 0 achilles;perseus\n");
        Pump(s, () => s.Game?.PickSeat == 0);
        Check(s.Place == Place.Game && s.Game!.NickOf(0) == "pepa", "ve hře");
    }

    private static void FakeGarbage()
    {
        var (s, server, _, _) = Connected();
        using var _s = server;
        server.Write("WELCOME lobby\n");
        server.ReadLine(s);
        var junk = new byte[256];
        new Random(7).NextBytes(junk);
        junk[0] = 0x01;
        server.Write(junk);
        Pump(s, () => s.Link == Link.Disconnected);
        Check(s.DisconnectReason == "The server sent invalid data.", s.DisconnectReason ?? "bez důvodu");
    }

    private static void FakeWrongState()
    {
        var (s, server, _, _) = Connected();
        using var _s = server;
        server.Write("WELCOME lobby\n");
        server.ReadLine(s);
        server.Write("ROOMS -\nHERO_PICKED 0 achilles\n");
        Pump(s, () => s.Link == Link.Disconnected);
        Check(s.DisconnectReason == "The server sent invalid data.", "HERO_PICKED v lobby");
    }

    private static void FakeReconnect()
    {
        var (s, server, now, setNow) = Connected();
        using var _s = server;
        server.Write("WELCOME game 2 0\n");
        Pump(s, () => s.Place == Place.Game);
        server.Drop();
        Pump(s, () => s.Link == Link.Reconnecting);
        // Za 2 s nový pokus se stejnou přezdívkou
        setNow(now() + Session.ReconnectEvery + 0.1);
        server.Accept(s);
        Check(server.ReadLine(s) == $"HELLO 1 {Catalog.DataHash} tester", "HELLO při obnově");
        server.Write("WELCOME lobby\n");
        Pump(s, () => s.Link == Link.Online);
        Check(s.Place == Place.Lobby && s.Notices.Contains("The game ended while you were disconnected."), "hra skončila");
    }

    private static void FakeSilence()
    {
        var (s, server, now, setNow) = Connected();
        using var _s = server;
        server.Write("WELCOME lobby\n");
        server.ReadLine(s);
        setNow(now() + Session.SilenceTimeout + 0.5);
        s.Poll();
        Check(s.Link == Link.Reconnecting, "po 15 s ticha obnova");
    }

    private static void FakeGiveUp()
    {
        var (s, server, now, setNow) = Connected();
        server.Write("WELCOME lobby\n");
        server.ReadLine(s);
        server.Dispose(); // server zmizí úplně, připojení se odmítají
        Pump(s, () => s.Link == Link.Reconnecting);
        for (int i = 0; i < 40 && s.Link == Link.Reconnecting; i++)
        {
            setNow(now() + 2);
            Pump(s, () => true);
            Thread.Sleep(20);
            s.Poll();
        }
        Check(s.Link == Link.Disconnected && s.DisconnectReason == "Lost connection to the server.",
            s.DisconnectReason ?? s.Link.ToString());
    }
}
