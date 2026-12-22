using System.Collections.Concurrent;
using System.Diagnostics;

namespace Agon.Net;

/// <summary>Stav spojení se serverem (protokol §5.5).</summary>
public enum Link { Disconnected, Connecting, Online, Reconnecting }

/// <summary>Kde je hráč na serveru (§5.3).</summary>
public enum Place { Lobby, Room, Game }

public sealed record RoomInfo(int Id, int Players, bool Waiting, string Creator);

/// <summary>
/// Klient protokolu: jedno spojení se serverem, stav hráče a hry, časovače a automatické
/// obnovení spojení. Nemá nic společného s Godotem; UI volá <see cref="Poll"/> každý snímek
/// v hlavním vlákně a čte vlastnosti. Síťové operace běží ve vláknech <see cref="Connection"/>,
/// takže Poll nikdy nečeká.
///
/// Každá zpráva serveru se kontroluje (formát, rozsahy, smysl v aktuálním stavu). Neplatná
/// data ukončí spojení s hláškou „Server poslal neplatná data“ a klient se sám nepřipojuje (§12.2).
/// </summary>
public sealed class Session
{
    // Časy z protokolu (§4.2, §4.3)
    public const double SilenceTimeout = 15;
    public const double ReconnectEvery = 2;
    public const double ReconnectGiveUp = 70;
    private const double ConnectTimeout = 5;
    private const double HelloTimeout = 5;
    // Při obnově se má zkoušet každé 2 s (§4.3), takže jeden pokus nesmí viset déle
    private const double ReconnectConnectTimeout = ReconnectEvery;
    private const double ReconnectHelloTimeout = 3;
    private const double QuitLinger = 2;

    private readonly ConcurrentQueue<NetEvent> _events = new();
    private readonly Func<double> _clock;
    private readonly BlockAssembler _blocks = new();
    private readonly Queue<string> _pending = new();

    private Connection? _conn;
    private Connection? _closing;
    private double _closingDeadline;
    private bool _handshakeDone;
    private double _attemptStarted;
    private double _lastReceived;
    private double _outageStarted;
    private double _nextAttempt;
    private bool _wasInGame;
    private bool _awaitMatchEnd;

    public Session(Func<double>? clock = null)
    {
        var watch = Stopwatch.StartNew();
        _clock = clock ?? (() => watch.Elapsed.TotalSeconds);
    }

    /// <summary>Hláška při výpadku serveru; pruh ve StatusOverlay k ní přidává odpočet.</summary>
    public const string ReconnectingText = "The server is unreachable. Reconnecting…";

    // ---- Stav pro UI ----

    public Link Link { get; private set; } = Link.Disconnected;
    public Place Place { get; private set; } = Place.Lobby;
    public string Host { get; private set; } = "";
    public int Port { get; private set; }
    public string Nick { get; private set; } = "";

    public List<RoomInfo> Rooms { get; private set; } = [];
    public int? RoomId { get; private set; }
    public GameModel? Game { get; private set; }

    /// <summary>Výsledek posledního zápasu, než ho UI potvrdí (<see cref="DismissMatchResult"/>).</summary>
    public MatchResult? MatchResult { get; private set; }
    /// <summary>Hra, ke které <see cref="MatchResult"/> patří (pro zobrazení plochy pod výsledkem).</summary>
    public GameModel? FinishedGame { get; private set; }

    /// <summary>Proč se spojení ukončilo; zobrazí obrazovka připojení. Null po QUIT.</summary>
    public string? DisconnectReason { get; private set; }

    /// <summary>Kolik sekund zbývá do vzdání obnovy spojení (pro zobrazení).</summary>
    public double ReconnectSecondsLeft => Math.Max(0, ReconnectGiveUp - (_clock() - _outageStarted));

    /// <summary>Do kdy (čas <see cref="Now"/>) se musí soupeř vrátit, když je offline.</summary>
    public double OpponentDeadline { get; private set; }

    public double Now => _clock();

    /// <summary>Čeká se na odpověď na tahovou akci, PICK nebo TAKE; UI nemá nabízet další.</summary>
    public bool ActionPending { get; private set; }

    /// <summary>Zvýší se při každé změně stavu; UI podle ní pozná, že má překreslit.</summary>
    public int Revision { get; private set; }

    /// <summary>Krátké zprávy pro hráče (odmítnutí, výpadky); UI je vybírá.</summary>
    public Queue<string> Notices { get; } = new();

    /// <summary>Popisy událostí hry pro záznam vedle plochy.</summary>
    public Queue<string> GameLog { get; } = new();

    /// <summary>Technický log (soubor, konzole).</summary>
    public Action<string> Log { get; set; } = Console.WriteLine;

    public bool Online => Link == Link.Online;

    // ---- Připojení ----

    /// <summary>
    /// Připojí se a pošle HELLO. Vstupy musí být už ověřené (<see cref="ValidateInput"/>).
    /// </summary>
    public void Connect(string host, int port, string nick)
    {
        Abandon();
        Host = host;
        Port = port;
        Nick = nick;
        DisconnectReason = null;
        Game = null;
        RoomId = null;
        Place = Place.Lobby;
        Rooms = [];
        _wasInGame = false;
        Link = Link.Connecting;
        StartAttempt();
        Changed();
    }

    /// <summary>Kontrola vstupů hráče. Vrátí popis chyby, nebo null, když je vše v pořádku.</summary>
    public static string? ValidateInput(string host, string port, string nick, out int portNumber)
    {
        portNumber = 0;
        host = host.Trim();
        if (host.Length == 0) return "Enter a server address.";
        if (host.Length > 253 || host.Any(c => c <= ' ' || c > '~'))
            return "The server address contains invalid characters.";
        if (!System.Net.IPAddress.TryParse(host, out _)
            && !host.All(c => char.IsAsciiLetterOrDigit(c) || c is '.' or '-'))
            return "The server address is not a valid IP address or host name.";
        if (!int.TryParse(port.Trim(), out portNumber) || portNumber is < 1 or > 65535)
            return "The port must be a number from 1 to 65535.";
        if (!Fields.IsNick(nick.Trim()))
            return "The nickname must be 1–16 characters: A–Z, a–z, 0–9, _ or -.";
        return null;
    }

    /// <summary>Hráč se odhlašuje: QUIT, ve hře kontumační prohra (§4.5).</summary>
    public void Quit()
    {
        if (Link == Link.Online && _conn is not null)
        {
            _conn.Send("QUIT");
            _closing = _conn;
            _closingDeadline = _clock() + QuitLinger;
            _conn = null;
        }
        else Abandon();
        GoDisconnected(null);
    }

    /// <summary>Okamžitě zavře spojení bez QUIT (konec aplikace, zrušení obnovy).</summary>
    public void Abandon()
    {
        _conn?.Close();
        _conn = null;
        if (Link != Link.Disconnected) GoDisconnected(null);
    }

    // ---- Požadavky ----

    private bool CanRequest => Link == Link.Online && _handshakeDone;

    private void Request(string command, string line)
    {
        if (_conn is null) return;
        _pending.Enqueue(command);
        _conn.Send(line);
        Log($">> {line}");
    }

    private bool Pending(string command) => _pending.Contains(command);

    public void ListRooms()
    {
        if (CanRequest && Place == Place.Lobby && !Pending("LIST")) Request("LIST", "LIST");
    }

    public void CreateRoom()
    {
        if (CanRequest && Place == Place.Lobby && !Pending("CREATE") && !Pending("JOIN")) Request("CREATE", "CREATE");
    }

    public void JoinRoom(int id)
    {
        if (CanRequest && Place == Place.Lobby && id > 0 && !Pending("CREATE") && !Pending("JOIN"))
            Request("JOIN", $"JOIN {id}");
    }

    public void Leave()
    {
        if (CanRequest && Place != Place.Lobby && !Pending("LEAVE")) Request("LEAVE", "LEAVE");
    }

    private bool CanAct => CanRequest && Place == Place.Game && Game is not null && !ActionPending
                           && Game.Opponent == OpponentState.Online;

    public bool CanPick(string hero) =>
        CanAct && Game!.PickSeat == Game.MySeat && Game.PickOffered.Contains(hero);

    public void Pick(string hero)
    {
        if (!CanPick(hero)) return;
        Act("PICK", $"PICK {Game!.PickVersion} {hero}");
    }

    public bool CanMove => CanAct && Game!.MyTurn && Game.Options is not null && !Game.Offers.Any(o => o.Reason == "shrine");

    public void Step(Hex hex)
    {
        if (CanMove && Game!.Options!.Steps.Contains(hex)) Act("STEP", $"STEP {Game.Options.Version} {hex}");
    }

    public void PhaseThrough(Hex hex)
    {
        if (CanMove && Game!.Options!.Phases.Contains(hex)) Act("PHASE", $"PHASE {Game.Options.Version} {hex}");
    }

    public void Ability(Hex hex)
    {
        if (CanMove && Game!.Options!.AbilityUsable && Game.Options.AbilityTargets.Contains(hex))
            Act("ABILITY", $"ABILITY {Game.Options.Version} {hex}");
    }

    public void EndTurn()
    {
        if (CanMove) Act("END_TURN", $"END_TURN {Game!.Options!.Version}");
    }

    public void Take(Offer offer, string upgrade)
    {
        if (!CanRequest || Place != Place.Game || Game is null || ActionPending) return;
        if (!Game.Offers.Contains(offer) || !offer.Choices.Contains(upgrade)) return;
        Act("TAKE", $"TAKE {offer.Id} {upgrade}");
        Game.TakeFromOffer(offer, upgrade);
    }

    private void Act(string command, string line)
    {
        ActionPending = true;
        Game?.ConsumeOptions();
        Request(command, line);
        Changed();
    }

    public void DismissMatchResult()
    {
        MatchResult = null;
        FinishedGame = null;
        Changed();
    }

    // ---- Hlavní smyčka ----

    /// <summary>Zpracuje vše, co přišlo ze sítě, a časovače. Volat často z hlavního vlákna.</summary>
    public void Poll()
    {
        double now = _clock();

        while (_events.TryDequeue(out var e))
        {
            if (e.Source == _closing && e is NetLine { Line: var l } && l.StartsWith("BYE"))
            {
                _closing.Close();
                _closing = null;
                continue;
            }
            if (e.Source != _conn) continue; // událost starého spojení
            Handle(e, now);
        }

        if (_closing is not null && now >= _closingDeadline)
        {
            _closing.Close();
            _closing = null;
        }

        switch (Link)
        {
            case Link.Online when now - _lastReceived > SilenceTimeout:
                Log("15 s bez zprávy od serveru, spojení považuji za ztracené");
                LoseConnection(now);
                break;

            case Link.Connecting when _conn is not null && now - _attemptStarted > ConnectTimeout + HelloTimeout:
                Fail("The server did not respond to the login.");
                break;

            case Link.Reconnecting:
                if (now - _outageStarted > ReconnectGiveUp)
                {
                    Fail("Lost connection to the server.");
                }
                else if (_conn is not null && now - _attemptStarted > ReconnectConnectTimeout + ReconnectHelloTimeout)
                {
                    _conn.Close();
                    _conn = null;
                }
                else if (_conn is null && now >= _nextAttempt)
                {
                    StartAttempt();
                }
                break;
        }
    }

    private void StartAttempt()
    {
        _blocks.Reset();
        _pending.Clear();
        _handshakeDone = false;
        ActionPending = false;
        _attemptStarted = _clock();
        _nextAttempt = _attemptStarted + ReconnectEvery;
        _conn = new Connection(_events);
        Log($"připojuji se k {Host}:{Port}");
        double timeout = Link == Link.Reconnecting ? ReconnectConnectTimeout : ConnectTimeout;
        _conn.Start(Host, Port, TimeSpan.FromSeconds(timeout));
    }

    private void Handle(NetEvent e, double now)
    {
        switch (e)
        {
            case NetConnected:
                _lastReceived = now;
                var hello = $"HELLO {Catalog.ProtocolVersion} {Catalog.DataHash} {Nick}";
                _pending.Enqueue("HELLO");
                _conn!.Send(hello);
                Log($">> {hello}");
                break;

            case NetConnectFailed f:
                Log($"připojení selhalo: {f.Reason}");
                _conn = null;
                if (Link == Link.Connecting) Fail($"Could not connect: {f.Reason}.");
                // Při obnově se za chvíli zkusí znovu (Poll)
                break;

            case NetClosed c:
                Log($"spojení skončilo: {c.Reason}");
                if (Link == Link.Connecting) Fail($"Could not log in: {c.Reason}.");
                else if (Link == Link.Online) LoseConnection(now);
                else _conn = null;
                break;

            case NetInvalid inv:
                InvalidData(inv.Reason, null);
                break;

            case NetLine line:
                _lastReceived = now;
                Log($"<< {line.Line}");
                try
                {
                    HandleLine(line.Line, now);
                }
                catch (ProtocolException ex)
                {
                    InvalidData(ex.Message, line.Line);
                }
                break;
        }
    }

    private void LoseConnection(double now)
    {
        _conn?.Close();
        _conn = null;
        _blocks.Reset();
        _pending.Clear();
        ActionPending = false;
        _handshakeDone = false;
        _wasInGame = Place == Place.Game;
        Link = Link.Reconnecting;
        _outageStarted = now;
        _nextAttempt = now + ReconnectEvery;
        Notice(ReconnectingText);
        Changed();
    }

    private void InvalidData(string reason, string? line)
    {
        Log($"NEPLATNÁ DATA OD SERVERU: {reason}" + (line is null ? "" : $" (řádek: {line})"));
        Fail("The server sent invalid data.");
    }

    private void Fail(string reason)
    {
        _conn?.Close();
        _conn = null;
        GoDisconnected(reason);
    }

    private void GoDisconnected(string? reason)
    {
        Link = Link.Disconnected;
        DisconnectReason = reason;
        Place = Place.Lobby;
        Game = null;
        RoomId = null;
        _pending.Clear();
        _blocks.Reset();
        _handshakeDone = false;
        ActionPending = false;
        _awaitMatchEnd = false;
        Changed();
    }

    private void Changed() => Revision++;

    private void Notice(string text)
    {
        Notices.Enqueue(text);
        Changed();
    }

    // ---- Zprávy serveru ----

    private void HandleLine(string raw, double now)
    {
        var m = Message.Parse(raw);

        if (!_handshakeDone)
        {
            HandleHandshake(m);
            return;
        }

        switch (_blocks.Feed(m))
        {
            case null:
                return;
            case Block block:
                HandleBlock(block);
                Changed();
                return;
        }

        HandleMessage(m, now);
        Changed();
    }

    private void HandleHandshake(Message m)
    {
        switch (m.Command)
        {
            case "WELCOME":
                Expect("HELLO", m);
                if (m.Fields.Length == 1 && m.Fields[0] == "lobby")
                {
                    bool gameLost = _wasInGame && Link == Link.Reconnecting;
                    EnterOnline();
                    EnterLobby();
                    if (gameLost) Notice("The game ended while you were disconnected.");
                }
                else if (m.Fields.Length == 3 && m.Fields[0] == "game")
                {
                    int room = Fields.Int(m.Fields[1], 1);
                    int seat = Fields.Seat(m.Fields[2]);
                    EnterOnline();
                    // Obnovení stavu (§4.4) přijde v dalších zprávách
                    RoomId = room;
                    Game = new GameModel(room, seat);
                    GameLog.Clear();
                    Place = Place.Game;
                    Notice("Reconnected to your game.");
                }
                else throw new ProtocolException("neplatný WELCOME");
                Changed();
                return;

            case "FAIL":
                Expect("HELLO", m);
                if (m.Fields.Length == 0) throw new ProtocolException("FAIL bez kódu");
                Fail(m.Fields[0] switch
                {
                    "VERSION_MISMATCH" => "The server uses a different protocol version.",
                    "DATA_MISMATCH" => "The server has different game data (another game version).",
                    "SERVER_FULL" => "The server is full.",
                    _ => throw new ProtocolException($"neznámý kód odmítnutí HELLO {m.Fields[0]}"),
                });
                return;

            case "BYE":
                HandleBye(m);
                return;

            default:
                throw new ProtocolException($"{m.Command} před přihlášením");
        }
    }

    private void EnterOnline()
    {
        _handshakeDone = true;
        Link = Link.Online;
        Game = null;
        RoomId = null;
        _awaitMatchEnd = false;
    }

    private void EnterLobby()
    {
        Place = Place.Lobby;
        Game = null;
        RoomId = null;
        ListRooms();
    }

    /// <summary>Odpověď musí patřit nejstaršímu nevyřízenému požadavku.</summary>
    private string Expect(string? command, Message m)
    {
        if (_pending.Count == 0) throw new ProtocolException($"odpověď {m.Command} bez požadavku");
        string head = _pending.Peek();
        if (command is not null && head != command)
            throw new ProtocolException($"odpověď {m.Command} na požadavek {head}");
        return _pending.Dequeue();
    }

    private void HandleBye(Message m)
    {
        Fields.Count(m.Fields, 1, "BYE");
        switch (Fields.OneOf(m.Fields[0], "QUIT", "PROTOCOL", "TIMEOUT", "REPLACED", "SHUTDOWN"))
        {
            case "QUIT":
                Fail("Logged out.");
                DisconnectReason = null;
                break;
            case "TIMEOUT":
                // Server nás neslyšel; z pohledu klienta výpadek spojení (§5.5)
                LoseConnection(_clock());
                break;
            case "PROTOCOL":
                Fail("The server disconnected you because of protocol errors.");
                break;
            case "REPLACED":
                Fail("Someone logged in with this nickname from another client.");
                break;
            case "SHUTDOWN":
                Fail("The server shut down.");
                break;
        }
    }

    private void HandleMessage(Message m, double now)
    {
        var f = m.Fields;
        switch (m.Command)
        {
            case "PING":
                Fields.Count(f, 0, "PING");
                _conn?.Send("PONG");
                return;

            case "BYE":
                HandleBye(m);
                return;

            case "WELCOME":
                throw new ProtocolException("WELCOME po přihlášení");

            case "OK":
            {
                Fields.Count(f, 0, "OK");
                string req = Expect(null, m);
                if (req is not ("PICK" or "STEP" or "PHASE" or "ABILITY" or "END_TURN" or "TAKE"))
                    throw new ProtocolException($"OK na požadavek {req}");
                ActionPending = false;
                return;
            }

            case "FAIL":
                if (f.Length == 0 || !f[0].All(c => char.IsAsciiLetterUpper(c) || c == '_'))
                    throw new ProtocolException("FAIL bez platného kódu");
                HandleFail(Expect(null, m), f[0]);
                return;

            case "ERROR":
                if (f.Length == 0 || !f[0].All(c => char.IsAsciiLetterUpper(c) || c == '_'))
                    throw new ProtocolException("ERROR bez platného kódu");
                string request = Expect(null, m);
                ActionPending = false;
                // Platný klient ERROR nedostane; jde o chybu klienta, ne serveru
                Log($"server odmítl {request} jako chybný: {f[0]}");
                Notice($"The server rejected the request ({f[0]}).");
                return;

            case "ROOMS":
            {
                Expect("LIST", m);
                Fields.Count(f, 1, "ROOMS");
                Rooms = Fields.List(f[0], ParseRoom);
                return;
            }

            case "JOINED":
            {
                string req = Expect(null, m);
                Fields.Count(f, 2, "JOINED");
                int id = Fields.Int(f[0], 1);
                int seat = Fields.Seat(f[1]);
                if (!((req == "CREATE" && seat == 0) || (req == "JOIN" && seat == 1)))
                    throw new ProtocolException($"JOINED {seat} na požadavek {req}");
                RoomId = id;
                GameLog.Clear();
                MatchResult = null;
                FinishedGame = null;
                if (seat == 0)
                {
                    Place = Place.Room;
                    Game = new GameModel(id, 0);
                    Game.Players[0].Nick = Nick;
                }
                else
                {
                    Place = Place.Game;
                    Game = new GameModel(id, 1);
                    Game.Players[1].Nick = Nick;
                }
                return;
            }

            case "LEFT":
                Expect("LEAVE", m);
                Fields.Count(f, 0, "LEFT");
                _awaitMatchEnd = Place == Place.Game;
                if (_awaitMatchEnd) FinishedGame = Game;
                EnterLobby();
                return;

            case "OPPONENT_JOINED":
                Fields.Count(f, 1, m.Command);
                if (Place != Place.Room || Game is null) throw new ProtocolException("OPPONENT_JOINED mimo čekající místnost");
                Game.Players[1].Nick = Fields.Nick(f[0]);
                Place = Place.Game;
                Notice($"{f[0]} joined.");
                return;

            case "MATCH_ENDED":
            {
                var game = Place == Place.Game ? Game : _awaitMatchEnd ? FinishedGame : null;
                if (game is null) throw new ProtocolException("MATCH_ENDED mimo hru");
                MatchResult = game.ParseMatchEnded(m);
                FinishedGame = game;
                _awaitMatchEnd = false;
                if (Place == Place.Game) EnterLobby();
                return;
            }
        }

        // Zbytek jsou oznámení během hry
        if (Place != Place.Game || Game is not { } g)
            throw new ProtocolException($"{m.Command} mimo hru");

        switch (m.Command)
        {
            case "PLAYER":
                g.ApplyPlayer(m);
                return;
            case "PICK_TURN":
                g.ApplyPickTurn(m);
                return;
            case "HERO_PICKED":
                g.ApplyHeroPicked(m);
                GameLog.Enqueue($"{g.NickOf(Fields.Seat(f[0]))} picked {Catalog.HeroName(f[1])}.");
                return;
            case "ROUND_START":
                g.ApplyRoundStart(m);
                GameLog.Enqueue($"— Round {g.RoundNumber}, {g.NickOf(g.Active)} goes first —");
                return;
            case "OFFER":
                g.ApplyOffer(m);
                return;
            case "OPPONENT_CHOOSING":
                g.ApplyOpponentChoosing(m);
                return;
            case "UPGRADE_TAKEN":
            {
                var log = new List<string>();
                g.ApplyUpgradeTaken(m, log);
                foreach (var l in log) GameLog.Enqueue(l);
                return;
            }
            case "ROUND_RESULT":
                g.ApplyRoundResult(m);
                return;
            case "OPPONENT_STATUS":
                HandleOpponentStatus(g, m, now);
                return;
            default:
                throw new ProtocolException($"neznámá zpráva {m.Command}");
        }
    }

    private static RoomInfo ParseRoom(string item)
    {
        var parts = item.Split(',');
        if (parts.Length != 4) throw new ProtocolException($"neplatná místnost '{item}'");
        int players = Fields.Int(parts[1], 0, 2);
        string state = Fields.OneOf(parts[2], "waiting", "playing");
        return new RoomInfo(Fields.Int(parts[0], 1), players, state == "waiting", Fields.Nick(parts[3]));
    }

    private void HandleFail(string request, string code)
    {
        if (request is "PICK" or "STEP" or "PHASE" or "ABILITY" or "END_TURN" or "TAKE") ActionPending = false;
        switch (code)
        {
            case "STALE":
                // Akce nad zastaralým stavem (dvojklik); nový stav už je na cestě
                return;
            case "PAUSED":
                Notice("The game is paused until your opponent reconnects.");
                return;
            case "OFFER_CLOSED":
                return;
            case "ROOM_LIMIT":
                Notice("The server has reached its room limit.");
                return;
            case "NO_SUCH_ROOM":
                Notice("That room no longer exists.");
                ListRooms();
                return;
            case "ROOM_FULL":
                Notice("That room is full.");
                ListRooms();
                return;
            case "LOCAL_ONLY":
                Notice("This server only runs local games.");
                return;
            default:
                Log($"neznámé odmítnutí {code} na {request}");
                Notice($"The server rejected the request ({code}).");
                return;
        }
    }

    private void HandleOpponentStatus(GameModel g, Message m, double now)
    {
        var f = m.Fields;
        if (f.Length is < 2 or > 3) throw new ProtocolException("OPPONENT_STATUS: špatný počet polí");
        if (Fields.Seat(f[0]) != g.OpponentSeat) throw new ProtocolException("OPPONENT_STATUS s mým místem");
        switch (f[1])
        {
            case "offline":
                Fields.Count(f, 3, m.Command);
                OpponentDeadline = now + Fields.Int(f[2], 0, 3600);
                g.Opponent = OpponentState.Offline;
                g.Players[g.OpponentSeat].Online = false;
                Notice($"{g.NickOf(g.OpponentSeat)} lost connection. The game is paused.");
                break;
            case "online":
                Fields.Count(f, 2, m.Command);
                g.Opponent = OpponentState.Online;
                g.Players[g.OpponentSeat].Online = true;
                Notice($"{g.NickOf(g.OpponentSeat)} is back. The game continues.");
                break;
            case "gone":
                Fields.Count(f, 2, m.Command);
                g.Opponent = OpponentState.Gone;
                g.Players[g.OpponentSeat].Online = false;
                Notice($"{g.NickOf(g.OpponentSeat)} did not reconnect.");
                break;
            default:
                throw new ProtocolException($"neplatný stav soupeře '{f[1]}'");
        }
    }

    private void HandleBlock(Block b)
    {
        if (Place != Place.Game || Game is not { } g)
            throw new ProtocolException($"blok {b.Name} mimo hru");
        switch (b.Name)
        {
            case "SNAPSHOT":
                g.ApplySnapshot(b);
                // Snímek nese i stav soupeře (§9.1)
                if (!g.Players[g.OpponentSeat].Online && g.Opponent == OpponentState.Online)
                    g.Opponent = OpponentState.Offline;
                break;
            case "EVENTS":
                foreach (var line in g.ApplyEvents(b)) GameLog.Enqueue(line);
                break;
            case "OPTIONS":
                g.ApplyOptions(b);
                break;
        }
    }
}
