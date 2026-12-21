namespace Agon.Net;

/// <summary>Jedna přijatá zpráva rozdělená na příkaz a pole.</summary>
public sealed record Message(string Command, string[] Fields, string Raw)
{
    public static Message Parse(string line)
    {
        // Pole jsou oddělena právě jednou mezerou (§1); prázdné pole je porušení formátu
        var parts = line.Split(' ');
        if (parts.Any(p => p.Length == 0))
            throw new ProtocolException("nadbytečná mezera ve zprávě");
        var command = parts[0];
        if (!command.All(c => char.IsAsciiLetterUpper(c) || c == '_'))
            throw new ProtocolException($"neplatný příkaz '{command}'");
        return new Message(command, parts[1..], line);
    }
}

/// <summary>Celý blok SNAPSHOT, EVENTS nebo OPTIONS (§1), zatím bez výkladu řádků.</summary>
public sealed record Block(string Name, int Version, List<Message> Lines);

/// <summary>
/// Skládá bloky z jednotlivých řádků. Uvnitř bloku smí být jen řádky typů, které k bloku
/// patří; cokoli jiného (i jiná zpráva serveru) je neplatná data.
/// </summary>
public sealed class BlockAssembler
{
    private static readonly Dictionary<string, string[]> Allowed = new()
    {
        ["SNAPSHOT"] = ["MATCH", "PLAYER", "BOARD", "TURN", "HERO", "SHRINE", "MARKER"],
        ["EVENTS"] = ["EV"],
        ["OPTIONS"] = ["STEPS", "SLICES", "PREVIEW", "PHASES", "ABILITY"],
    };

    /// <summary>Nejvíc řádků v jednom bloku; ochrana před nekonečným blokem.</summary>
    private const int MaxLines = 512;

    private string? _name;
    private int _version;
    private List<Message> _lines = [];

    public bool InBlock => _name is not null;

    /// <summary>
    /// Zpracuje zprávu. Vrátí ji samotnou (mimo blok), hotový <see cref="Block"/> (na řádku
    /// …_END), nebo null (řádek uvnitř rozpracovaného bloku).
    /// </summary>
    public object? Feed(Message m)
    {
        if (_name is null)
        {
            if (!m.Command.EndsWith("_BEGIN")) return m;
            var name = m.Command[..^"_BEGIN".Length];
            if (!Allowed.ContainsKey(name)) throw new ProtocolException($"neznámý blok {m.Command}");
            Fields.Count(m.Fields, 1, m.Command);
            _name = name;
            _version = Fields.Int(m.Fields[0], 0);
            _lines = [];
            return null;
        }

        if (m.Command == _name + "_END")
        {
            Fields.Count(m.Fields, 0, m.Command);
            var block = new Block(_name, _version, _lines);
            _name = null;
            _lines = [];
            return block;
        }

        if (!Allowed[_name].Contains(m.Command))
            throw new ProtocolException($"řádek {m.Command} nepatří do bloku {_name}");
        if (_lines.Count >= MaxLines) throw new ProtocolException($"blok {_name} je příliš dlouhý");
        _lines.Add(m);
        return null;
    }

    public void Reset()
    {
        _name = null;
        _lines = [];
    }
}
