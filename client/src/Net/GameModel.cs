namespace Agon.Net;

public enum MatchPhase { Select, Playing, Upgrades, Over }

public enum OpponentState { Online, Offline, Gone }

public sealed class PlayerView
{
    public string Nick { get; set; } = "";
    public bool Online { get; set; } = true;
}

public sealed class HeroView
{
    public int Seat { get; init; }
    public string HeroId { get; set; } = "";
    public Hex Position { get; set; }
    public int Hp { get; set; }
    public int MaxHp { get; set; }
    public int Mp { get; set; }
    public int MpPerTurn { get; set; }
    public int CooldownRemaining { get; set; }
    public int Cooldown { get; set; }
    public int AbilityRange { get; set; }
    /// <summary>"heel", "ichor", nebo null u hrdinů bez parity.</summary>
    public string? Parity { get; set; }
    public bool Petrified { get; set; }
    public List<string> Upgrades { get; set; } = [];

    public HeroInfo Info => Catalog.Hero(HeroId);
}

public sealed record SlicePreview(Hex At, int Wound, int Slam, bool Fell, Hex EnemyEnds);

/// <summary>Platné tahy z posledního bloku OPTIONS (§9.3).</summary>
public sealed class Options
{
    public int Version { get; init; }
    public HashSet<Hex> Steps { get; init; } = [];
    public HashSet<Hex> Slices { get; init; } = [];
    public Dictionary<Hex, SlicePreview> Previews { get; init; } = [];
    public HashSet<Hex> Phases { get; init; } = [];
    public bool AbilityUsable { get; init; }
    public HashSet<Hex> AbilityTargets { get; init; } = [];
}

/// <summary>Otevřená nabídka vylepšení (§10).</summary>
public sealed class Offer
{
    public int Id { get; init; }
    public int Picks { get; set; }
    public string Reason { get; init; } = "";
    public List<string> Choices { get; init; } = [];
}

public sealed record RoundResult(int? Winner, string Reason, int Wins0, int Wins1);

public sealed record MatchResult(int Winner, int Wins0, int Wins1, string Reason, int MySeat, string[] Nicks);

/// <summary>
/// Stav jedné hry, jak ho klient zná ze zpráv serveru: poslední SNAPSHOT a události po něm.
/// Nic z toho klient sám nevyhodnocuje; jen přebírá, co server poslal, a kontroluje, že
/// to dává smysl (§12.2). Neplatná data → <see cref="ProtocolException"/>.
/// </summary>
public sealed class GameModel(int roomId, int mySeat)
{
    public int RoomId { get; } = roomId;
    public int MySeat { get; } = mySeat;
    public int OpponentSeat => 1 - MySeat;

    public PlayerView[] Players { get; } = [new(), new()];

    /// <summary>Poslední známá verze stavu <c>v</c>.</summary>
    public int Version { get; private set; } = -1;

    // ---- Výběr hrdinů ----
    public int? PickSeat { get; private set; }
    public int PickVersion { get; private set; }
    public List<string> PickOffered { get; private set; } = [];
    public string?[] Picked { get; } = new string?[2];

    // ---- Zápas ----
    public bool HasSnapshot { get; private set; }
    public MatchPhase Phase { get; private set; } = MatchPhase.Select;
    public int RoundNumber { get; private set; }
    public int[] Wins { get; } = new int[2];
    public int WinsNeeded { get; private set; }

    public int Radius { get; private set; }
    public int SurvivingRadius { get; private set; }
    public Dictionary<Hex, char> Terrain { get; } = [];

    public int Turn { get; private set; }
    public int Active { get; private set; }
    public int SlicesUsed { get; private set; }
    public int SliceCap { get; private set; }
    public bool AbilityUsed { get; private set; }
    public int? TurnsUntilCollapse { get; private set; }

    public HeroView[] Heroes { get; } = [new() { Seat = 0 }, new() { Seat = 1 }];
    public Dictionary<Hex, int?> Shrines { get; } = [];
    public List<(Hex At, string Kind, int Owner)> Markers { get; } = [];

    public bool RoundOver { get; private set; }
    public RoundResult? LastRound { get; private set; }

    public Options? Options { get; private set; }
    public List<Offer> Offers { get; } = [];
    public bool OpponentChoosing { get; private set; }

    public OpponentState Opponent { get; set; } = OpponentState.Online;

    public bool MyTurn => HasSnapshot && Phase == MatchPhase.Playing && !RoundOver && Active == MySeat;

    public string NickOf(int seat) => Players[seat].Nick.Length > 0 ? Players[seat].Nick : $"player {seat + 1}";

    private void CheckVersion(int v)
    {
        if (v < Version) throw new ProtocolException($"verze stavu klesla z {Version} na {v}");
        Version = v;
    }

    private void RequireSnapshot(string what)
    {
        if (!HasSnapshot) throw new ProtocolException($"{what} před prvním SNAPSHOT");
    }

    // ---- Výběr hrdinů (§8) ----

    public void ApplyPlayer(Message m)
    {
        Fields.Count(m.Fields, 3, m.Command);
        int seat = Fields.Seat(m.Fields[0]);
        Players[seat].Nick = Fields.Nick(m.Fields[1]);
        Players[seat].Online = Fields.OneOf(m.Fields[2], "online", "offline") == "online";
    }

    public void ApplyPickTurn(Message m)
    {
        Fields.Count(m.Fields, 3, m.Command);
        if (HasSnapshot && Phase != MatchPhase.Select) throw new ProtocolException("PICK_TURN mimo výběr hrdinů");
        int v = Fields.Int(m.Fields[0], 0);
        CheckVersion(v);
        PickVersion = v;
        PickSeat = Fields.Seat(m.Fields[1]);
        PickOffered = Fields.List(m.Fields[2], Fields.HeroId);
        if (PickOffered.Count == 0) throw new ProtocolException("PICK_TURN s prázdnou nabídkou");
        if (Picked[PickSeat.Value] is not null) throw new ProtocolException("PICK_TURN pro hráče, který už vybral");
    }

    public void ApplyHeroPicked(Message m)
    {
        Fields.Count(m.Fields, 2, m.Command);
        int seat = Fields.Seat(m.Fields[0]);
        Picked[seat] = Fields.HeroId(m.Fields[1]);
        if (PickSeat == seat) PickSeat = null;
    }

    // ---- Kolo (§9) ----

    public void ApplyRoundStart(Message m)
    {
        Fields.Count(m.Fields, 2, m.Command);
        RoundNumber = Fields.Int(m.Fields[0], 1);
        Active = Fields.Seat(m.Fields[1]);
        PickSeat = null;
        RoundOver = false;
        Offers.Clear();
        OpponentChoosing = false;
        Options = null;
        Phase = MatchPhase.Playing;
    }

    public void ApplySnapshot(Block b)
    {
        CheckVersion(b.Version);
        var lines = b.Lines;
        int i = 0;
        Message Next(string command)
        {
            if (i >= lines.Count || lines[i].Command != command)
                throw new ProtocolException($"SNAPSHOT: čekán řádek {command}");
            return lines[i++];
        }

        var match = Next("MATCH");
        Fields.Count(match.Fields, 5, "MATCH");
        int round = Fields.Int(match.Fields[0], 1);
        int w0 = Fields.Int(match.Fields[1], 0, 100), w1 = Fields.Int(match.Fields[2], 0, 100);
        int needed = Fields.Int(match.Fields[3], 1, 100);
        var phase = Fields.OneOf(match.Fields[4], "select", "playing", "upgrades", "over") switch
        {
            "select" => MatchPhase.Select,
            "playing" => MatchPhase.Playing,
            "upgrades" => MatchPhase.Upgrades,
            _ => MatchPhase.Over,
        };

        var players = new (string Nick, bool Online)[2];
        for (int seat = 0; seat < 2; seat++)
        {
            var p = Next("PLAYER");
            Fields.Count(p.Fields, 3, "PLAYER");
            if (Fields.Seat(p.Fields[0]) != seat) throw new ProtocolException("SNAPSHOT: PLAYER ve špatném pořadí");
            players[seat] = (Fields.Nick(p.Fields[1]), Fields.OneOf(p.Fields[2], "online", "offline") == "online");
        }

        var board = Next("BOARD");
        Fields.Count(board.Fields, 3, "BOARD");
        int radius = Fields.Int(board.Fields[0], 1, 12);
        int surviving = Fields.Int(board.Fields[1], 0, radius);
        string terrain = board.Fields[2];
        if (terrain.Length != Hex.CountFor(radius))
            throw new ProtocolException($"BOARD: řetězec terénu má {terrain.Length} znaků místo {Hex.CountFor(radius)}");
        if (terrain.Any(c => ".sbcho".IndexOf(c) < 0))
            throw new ProtocolException("BOARD: neznámý znak terénu");

        var turn = Next("TURN");
        Fields.Count(turn.Fields, 6, "TURN");
        int turnNo = Fields.Int(turn.Fields[0], 0, 10000);
        int active = Fields.Seat(turn.Fields[1]);
        int slicesUsed = Fields.Int(turn.Fields[2], 0, 100);
        int sliceCap = Fields.Int(turn.Fields[3], 0, 100);
        bool abilityUsed = Fields.Bool(turn.Fields[4]);
        int? untilCollapse = Fields.OptInt(turn.Fields[5], 0, 10000);

        var heroes = new HeroView[2];
        for (int seat = 0; seat < 2; seat++)
        {
            var h = Next("HERO");
            Fields.Count(h.Fields, 13, "HERO");
            if (Fields.Seat(h.Fields[0]) != seat) throw new ProtocolException("SNAPSHOT: HERO ve špatném pořadí");
            heroes[seat] = new HeroView
            {
                Seat = seat,
                HeroId = Fields.HeroId(h.Fields[1]),
                Position = Fields.Hex(h.Fields[2], radius),
                Hp = Fields.Int(h.Fields[3], -1000, 1000),
                MaxHp = Fields.Int(h.Fields[4], 0, 1000),
                Mp = Fields.Int(h.Fields[5], 0, 100),
                MpPerTurn = Fields.Int(h.Fields[6], 0, 100),
                CooldownRemaining = Fields.Int(h.Fields[7], 0, 100),
                Cooldown = Fields.Int(h.Fields[8], 0, 100),
                AbilityRange = Fields.Int(h.Fields[9], 0, 100),
                Parity = Fields.OneOf(h.Fields[10], "heel", "ichor", "-") is var par && par == "-" ? null : par,
                Petrified = Fields.Bool(h.Fields[11]),
                Upgrades = Fields.List(h.Fields[12], Fields.UpgradeId),
            };
        }

        var shrines = new Dictionary<Hex, int?>();
        while (i < lines.Count && lines[i].Command == "SHRINE")
        {
            var s = lines[i++];
            Fields.Count(s.Fields, 2, "SHRINE");
            shrines[Fields.Hex(s.Fields[0], radius)] = Fields.OptSeat(s.Fields[1]);
        }

        var markers = new List<(Hex, string, int)>();
        while (i < lines.Count && lines[i].Command == "MARKER")
        {
            var mk = lines[i++];
            Fields.Count(mk.Fields, 3, "MARKER");
            markers.Add((Fields.Hex(mk.Fields[0], radius), Fields.OneOf(mk.Fields[1], "snare", "thread"),
                Fields.Seat(mk.Fields[2])));
        }

        if (i != lines.Count) throw new ProtocolException($"SNAPSHOT: nečekaný řádek {lines[i].Command}");

        // Vše je platné, stav se nahradí celý
        HasSnapshot = true;
        RoundNumber = round;
        Wins[0] = w0;
        Wins[1] = w1;
        WinsNeeded = needed;
        Phase = phase;
        for (int seat = 0; seat < 2; seat++)
        {
            Players[seat].Nick = players[seat].Nick;
            Players[seat].Online = players[seat].Online;
            Picked[seat] = heroes[seat].HeroId;
        }
        PickSeat = null;

        Radius = radius;
        SurvivingRadius = surviving;
        Terrain.Clear();
        int k = 0;
        foreach (var hex in Hex.Board(radius)) Terrain[hex] = terrain[k++];

        Turn = turnNo;
        Active = active;
        SlicesUsed = slicesUsed;
        SliceCap = sliceCap;
        AbilityUsed = abilityUsed;
        TurnsUntilCollapse = untilCollapse;

        for (int seat = 0; seat < 2; seat++) CopyHero(heroes[seat], Heroes[seat]);
        Shrines.Clear();
        foreach (var (at, owner) in shrines) Shrines[at] = owner;
        Markers.Clear();
        Markers.AddRange(markers);

        RoundOver = phase != MatchPhase.Playing;
        Options = null;
    }

    private static void CopyHero(HeroView from, HeroView to)
    {
        to.HeroId = from.HeroId;
        to.Position = from.Position;
        to.Hp = from.Hp;
        to.MaxHp = from.MaxHp;
        to.Mp = from.Mp;
        to.MpPerTurn = from.MpPerTurn;
        to.CooldownRemaining = from.CooldownRemaining;
        to.Cooldown = from.Cooldown;
        to.AbilityRange = from.AbilityRange;
        to.Parity = from.Parity;
        to.Petrified = from.Petrified;
        to.Upgrades = from.Upgrades;
    }

    /// <summary>
    /// Promítne blok EVENTS do stavu (§9.2) a vrátí popis událostí pro záznam hry.
    /// Nejdřív se celý blok zkontroluje, teprve pak se použije.
    /// </summary>
    public List<string> ApplyEvents(Block b)
    {
        RequireSnapshot("EVENTS");
        CheckVersion(b.Version);
        if (b.Lines.Count == 0) throw new ProtocolException("prázdný blok EVENTS");

        var actions = new List<Action>();
        var log = new List<string>();
        foreach (var line in b.Lines) actions.Add(ParseEvent(line, log));

        Options = null; // po změně stavu platí jen nový blok OPTIONS
        foreach (var apply in actions) apply();
        return log;
    }

    private Action ParseEvent(Message m, List<string> log)
    {
        var f = m.Fields;
        if (f.Length == 0) throw new ProtocolException("EV bez typu");
        string type = f[0];
        var a = f[1..];
        int r = Radius;
        string Name(int seat) => $"{NickOf(seat)} ({Catalog.HeroName(Heroes[seat].HeroId)})";

        switch (type)
        {
            case "turn_began":
            {
                Fields.Count(a, 3, type);
                int seat = Fields.Seat(a[0]), turn = Fields.Int(a[1], 0, 10000), mp = Fields.Int(a[2], 0, 100);
                log.Add($"Turn {turn}: {Name(seat)}, move points: {mp}.");
                return () =>
                {
                    Active = seat;
                    Turn = turn;
                    SlicesUsed = 0;
                    AbilityUsed = false;
                    var h = Heroes[seat];
                    h.Mp = mp;
                    // Přebíjení se počítá ve vlastních tazích hrdiny; zkamenění platí jen pro tento tah
                    if (h.CooldownRemaining > 0) h.CooldownRemaining--;
                    h.Petrified = false;
                    TurnsUntilCollapse = Catalog.TurnsUntilCollapse(turn, SurvivingRadius);
                };
            }
            case "turn_ended":
            {
                Fields.Count(a, 2, type);
                int seat = Fields.Seat(a[0]);
                Fields.Int(a[1], 0, 10000);
                return () => Heroes[seat].Mp = 0;
            }
            case "parity":
            {
                Fields.Count(a, 2, type);
                int seat = Fields.Seat(a[0]);
                bool heel = Fields.Bool(a[1]);
                log.Add($"{Name(seat)} is in {(heel ? "Heel (takes double damage)" : "Ichor (takes no damage)")}.");
                return () => Heroes[seat].Parity = heel ? "heel" : "ichor";
            }
            case "stepped":
            {
                Fields.Count(a, 4, type);
                int seat = Fields.Seat(a[0]);
                Fields.Hex(a[1], r);
                var to = Fields.Hex(a[2], r);
                int cost = Fields.Int(a[3], 0, 100);
                return () =>
                {
                    Heroes[seat].Position = to;
                    Heroes[seat].Mp = Math.Max(0, Heroes[seat].Mp - cost);
                };
            }
            case "phased":
            {
                Fields.Count(a, 5, type);
                int seat = Fields.Seat(a[0]);
                Fields.Hex(a[1], r);
                var through = Fields.Hex(a[2], r);
                var to = Fields.Hex(a[3], r);
                int cost = Fields.Int(a[4], 0, 100);
                log.Add($"{Name(seat)} moved through the boulder at {through}.");
                return () =>
                {
                    Heroes[seat].Position = to;
                    Heroes[seat].Mp = Math.Max(0, Heroes[seat].Mp - cost);
                };
            }
            case "sliced":
            {
                Fields.Count(a, 3, type);
                int attacker = Fields.Seat(a[0]);
                Fields.Seat(a[1]);
                int raw = Fields.Int(a[2], 0, 1000);
                log.Add($"{Name(attacker)} slices for {raw}.");
                return () => SlicesUsed++;
            }
            case "ability":
            {
                Fields.Count(a, 3, type);
                int seat = Fields.Seat(a[0]);
                string ability = Fields.AbilityId(a[1]);
                Fields.Hex(a[2], r);
                log.Add($"{Name(seat)} uses {Catalog.AbilityName(ability)}.");
                return () =>
                {
                    AbilityUsed = true;
                    Heroes[seat].CooldownRemaining = Heroes[seat].Cooldown;
                };
            }
            case "petrified":
            {
                Fields.Count(a, 1, type);
                int seat = Fields.Seat(a[0]);
                log.Add($"{Name(seat)} is petrified and can't move next turn.");
                return () => Heroes[seat].Petrified = true;
            }
            case "pushed":
            {
                Fields.Count(a, 4, type);
                int seat = Fields.Seat(a[0]);
                Fields.Hex(a[1], r);
                var to = Fields.Hex(a[2], r);
                int hexes = Fields.Int(a[3], 0, 100);
                log.Add($"{Name(seat)} is pushed {hexes} {(hexes == 1 ? "hex" : "hexes")}.");
                return () => Heroes[seat].Position = to;
            }
            case "slammed":
            {
                Fields.Count(a, 3, type);
                int seat = Fields.Seat(a[0]);
                // Náraz do okraje plochy: pole překážky leží těsně za okrajem (§9.2)
                var into = Fields.Hex(a[1], r + 1);
                int dmg = Fields.Int(a[2], 0, 1000);
                log.Add(into.Length > r
                    ? $"{Name(seat)} hits the board edge for {dmg}."
                    : $"{Name(seat)} hits an obstacle for {dmg}.");
                return () => { };
            }
            case "fell":
            {
                Fields.Count(a, 3, type);
                int seat = Fields.Seat(a[0]);
                Fields.Hex(a[1], r);
                var landed = Fields.Hex(a[2], r);
                log.Add($"{Name(seat)} falls into a chasm and lands on {landed}.");
                return () => Heroes[seat].Position = landed;
            }
            case "damaged":
            {
                Fields.Count(a, 5, type);
                int seat = Fields.Seat(a[0]);
                Fields.Int(a[1], -1000, 1000);
                Fields.Int(a[2], -1000, 1000);
                int wound = Fields.Int(a[3], 0, 1000);
                int hpAfter = Fields.Int(a[4], -1000, 1000);
                log.Add(wound == 0
                    ? $"{Name(seat)} takes no damage."
                    : $"{Name(seat)} takes {wound} damage, {Math.Max(hpAfter, 0)} HP left.");
                return () => Heroes[seat].Hp = hpAfter;
            }
            case "shrine_claimed":
            {
                Fields.Count(a, 2, type);
                int seat = Fields.Seat(a[0]);
                var at = Fields.Hex(a[1], r);
                log.Add($"{Name(seat)} claimed the shrine.");
                return () => Shrines[at] = seat;
            }
            case "ring_collapsed":
            {
                Fields.Count(a, 2, type);
                int ring = Fields.Int(a[0], 0, r);
                var hexes = Fields.HexList(a[1], r);
                log.Add("The outer ring collapsed.");
                return () =>
                {
                    foreach (var h in hexes) Terrain[h] = 'c';
                    SurvivingRadius = Math.Min(SurvivingRadius, Math.Max(0, ring - 1));
                    // Odpočet od příštího tahu přepočítá turn_began
                    TurnsUntilCollapse = null;
                };
            }
            case "round_ended":
            {
                Fields.Count(a, 2, type);
                int? winner = Fields.OptSeat(a[0]);
                string reason = Fields.OneOf(a[1], "knockout", "deadline", "draw");
                if ((winner is null) != (reason == "draw"))
                    throw new ProtocolException("round_ended: vítěz neodpovídá důvodu");
                log.Add(winner is { } w
                    ? $"{NickOf(w)} won the round ({(reason == "knockout" ? "knockout" : "more HP at the turn limit")})."
                    : "The round is a draw and will be replayed.");
                return () => RoundOver = true;
            }
            default:
                throw new ProtocolException($"neznámá událost '{type}'");
        }
    }

    // ---- Platné tahy (§9.3) ----

    public void ApplyOptions(Block b)
    {
        RequireSnapshot("OPTIONS");
        CheckVersion(b.Version);
        if (!MyTurn) throw new ProtocolException("OPTIONS, když hráč není na tahu");
        if (Offers.Any(o => o.Reason == "shrine")) throw new ProtocolException("OPTIONS při otevřené nabídce ze svatyně");

        var lines = b.Lines;
        int i = 0;
        Message Next(string command)
        {
            if (i >= lines.Count || lines[i].Command != command)
                throw new ProtocolException($"OPTIONS: čekán řádek {command}");
            return lines[i++];
        }
        int r = Radius;

        var stepsLine = Next("STEPS");
        Fields.Count(stepsLine.Fields, 1, "STEPS");
        var steps = Fields.HexList(stepsLine.Fields[0], r).ToHashSet();

        var slicesLine = Next("SLICES");
        Fields.Count(slicesLine.Fields, 1, "SLICES");
        var slices = Fields.HexList(slicesLine.Fields[0], r).ToHashSet();
        if (!slices.IsSubsetOf(steps)) throw new ProtocolException("OPTIONS: SLICES není podmnožinou STEPS");

        var previews = new Dictionary<Hex, SlicePreview>();
        while (i < lines.Count && lines[i].Command == "PREVIEW")
        {
            var p = lines[i++];
            Fields.Count(p.Fields, 5, "PREVIEW");
            var at = Fields.Hex(p.Fields[0], r);
            if (!slices.Contains(at) || previews.ContainsKey(at))
                throw new ProtocolException("OPTIONS: PREVIEW pro pole mimo SLICES");
            previews[at] = new SlicePreview(at, Fields.Int(p.Fields[1], 0, 1000), Fields.Int(p.Fields[2], 0, 1000),
                Fields.Bool(p.Fields[3]), Fields.Hex(p.Fields[4], r));
        }
        if (previews.Count != slices.Count) throw new ProtocolException("OPTIONS: chybí PREVIEW");

        var phasesLine = Next("PHASES");
        Fields.Count(phasesLine.Fields, 1, "PHASES");
        var phases = Fields.HexList(phasesLine.Fields[0], r).ToHashSet();

        var ability = Next("ABILITY");
        Fields.Count(ability.Fields, 2, "ABILITY");
        bool usable = Fields.Bool(ability.Fields[0]);
        var targets = Fields.HexList(ability.Fields[1], r).ToHashSet();

        if (i != lines.Count) throw new ProtocolException($"OPTIONS: nečekaný řádek {lines[i].Command}");

        Options = new Options
        {
            Version = b.Version,
            Steps = steps,
            Slices = slices,
            Previews = previews,
            Phases = phases,
            AbilityUsable = usable,
            AbilityTargets = targets,
        };
    }

    /// <summary>Akce odeslána: do odpovědi serveru už staré možnosti nenabízet.</summary>
    public void ConsumeOptions() => Options = null;

    // ---- Nabídky vylepšení (§10) ----

    public Offer ApplyOffer(Message m)
    {
        RequireSnapshot("OFFER");
        Fields.Count(m.Fields, 4, m.Command);
        var offer = new Offer
        {
            Id = Fields.Int(m.Fields[0], 0),
            Picks = Fields.Int(m.Fields[1], 1, 10),
            Reason = Fields.OneOf(m.Fields[2], "shrine", "round_won", "knocked_out"),
            Choices = Fields.List(m.Fields[3], Fields.UpgradeId),
        };
        if (offer.Choices.Count < offer.Picks) throw new ProtocolException("OFFER: méně vylepšení než voleb");
        Offers.RemoveAll(o => o.Id == offer.Id);
        Offers.Add(offer);
        if (offer.Reason == "shrine") Options = null;
        return offer;
    }

    public void ApplyOpponentChoosing(Message m)
    {
        RequireSnapshot(m.Command);
        Fields.Count(m.Fields, 1, m.Command);
        if (Fields.Seat(m.Fields[0]) != OpponentSeat) throw new ProtocolException("OPPONENT_CHOOSING s mým místem");
        OpponentChoosing = true;
    }

    public void ApplyUpgradeTaken(Message m, List<string> log)
    {
        RequireSnapshot(m.Command);
        Fields.Count(m.Fields, 2, m.Command);
        int seat = Fields.Seat(m.Fields[0]);
        string upgrade = Fields.UpgradeId(m.Fields[1]);
        log.Add($"{NickOf(seat)} took the upgrade {Catalog.UpgradeName(upgrade)}.");
        if (seat == OpponentSeat) OpponentChoosing = false;
    }

    /// <summary>Hráč poslal TAKE: volba z nabídky zmizí, po poslední volbě i nabídka.</summary>
    public void TakeFromOffer(Offer offer, string upgrade)
    {
        offer.Choices.Remove(upgrade);
        offer.Picks--;
        if (offer.Picks <= 0) Offers.Remove(offer);
    }

    public void CloseOffer(int offerId) => Offers.RemoveAll(o => o.Id == offerId);

    // ---- Konec kola a zápasu (§11) ----

    public RoundResult ApplyRoundResult(Message m)
    {
        RequireSnapshot(m.Command);
        Fields.Count(m.Fields, 4, m.Command);
        var result = new RoundResult(Fields.OptSeat(m.Fields[0]),
            Fields.OneOf(m.Fields[1], "knockout", "deadline", "draw"),
            Fields.Int(m.Fields[2], 0, 100), Fields.Int(m.Fields[3], 0, 100));
        Wins[0] = result.Wins0;
        Wins[1] = result.Wins1;
        RoundOver = true;
        Options = null;
        LastRound = result;
        if (result.Winner is not null) Phase = MatchPhase.Upgrades;
        return result;
    }

    public MatchResult ParseMatchEnded(Message m)
    {
        Fields.Count(m.Fields, 4, m.Command);
        var result = new MatchResult(Fields.Seat(m.Fields[0]), Fields.Int(m.Fields[1], 0, 100),
            Fields.Int(m.Fields[2], 0, 100), Fields.OneOf(m.Fields[3], "rounds", "forfeit"), MySeat,
            [NickOf(0), NickOf(1)]);
        Wins[0] = result.Wins0;
        Wins[1] = result.Wins1;
        Phase = MatchPhase.Over;
        RoundOver = true;
        Options = null;
        Offers.Clear();
        return result;
    }
}
