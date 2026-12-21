using System.Globalization;

namespace Agon.Net;

/// <summary>
/// Server poslal neplatná data (§12.2). Vzniká jen při kontrole příchozích zpráv a vždy ji
/// zachytí <see cref="Session"/>, která pak spojení ukončí. Mimo síťovou vrstvu neproniká.
/// </summary>
public sealed class ProtocolException(string message) : Exception(message);

/// <summary>
/// Čtení a kontrola jednotlivých polí zpráv podle datových typů protokolu (§2).
/// Každá metoda buď vrátí platnou hodnotu, nebo vyhodí <see cref="ProtocolException"/>.
/// </summary>
public static class Fields
{
    public const int MaxLineBytes = 1024;
    public const int NickMaxLength = 16;
    public const int IdMaxLength = 32;

    public static int Int(string field, int min = int.MinValue, int max = int.MaxValue)
    {
        // Jen desítkový zápis s volitelným '-', bez mezer a znamének '+'
        if (field.Length == 0 || field.Length > 11)
            throw new ProtocolException($"neplatné číslo '{field}'");
        for (int i = 0; i < field.Length; i++)
        {
            char c = field[i];
            if (!(char.IsAsciiDigit(c) || (c == '-' && i == 0 && field.Length > 1)))
                throw new ProtocolException($"neplatné číslo '{field}'");
        }
        if (!int.TryParse(field, NumberStyles.AllowLeadingSign, CultureInfo.InvariantCulture, out int value))
            throw new ProtocolException($"číslo mimo rozsah '{field}'");
        if (value < min || value > max)
            throw new ProtocolException($"hodnota {value} mimo rozsah {min}..{max}");
        return value;
    }

    public static bool Bool(string field) => field switch
    {
        "0" => false,
        "1" => true,
        _ => throw new ProtocolException($"neplatná hodnota bool '{field}'"),
    };

    public static int Seat(string field) => Int(field, 0, 1);

    public static int? OptSeat(string field) => field == "-" ? null : Seat(field);

    public static int? OptInt(string field, int min = int.MinValue, int max = int.MaxValue) =>
        field == "-" ? null : Int(field, min, max);

    /// <summary>Pole <c>q,r</c>, které musí ležet na ploše o daném poloměru.</summary>
    public static Hex Hex(string field, int radius)
    {
        int comma = field.IndexOf(',');
        if (comma <= 0 || comma != field.LastIndexOf(','))
            throw new ProtocolException($"neplatné pole '{field}'");
        var hex = new Hex(Int(field[..comma], -1000, 1000), Int(field[(comma + 1)..], -1000, 1000));
        if (!hex.OnBoard(radius))
            throw new ProtocolException($"pole {hex} je mimo plochu");
        return hex;
    }

    /// <summary>Seznam položek oddělených ';', prázdný seznam je '-'.</summary>
    public static List<T> List<T>(string field, Func<string, T> item)
    {
        if (field == "-") return [];
        var parts = field.Split(';');
        var result = new List<T>(parts.Length);
        foreach (var part in parts) result.Add(item(part));
        return result;
    }

    public static List<Hex> HexList(string field, int radius) => List(field, f => Hex(f, radius));

    public static bool IsId(string s) =>
        s.Length is > 0 and <= IdMaxLength && s.All(c => char.IsAsciiLetterLower(c) || char.IsAsciiDigit(c) || c == '_');

    public static bool IsNick(string s) =>
        s.Length is > 0 and <= NickMaxLength && s.All(c => char.IsAsciiLetterOrDigit(c) || c == '_' || c == '-');

    public static string Nick(string field) =>
        IsNick(field) ? field : throw new ProtocolException($"neplatná přezdívka '{field}'");

    public static string HeroId(string field) =>
        Catalog.Heroes.ContainsKey(field) ? field : throw new ProtocolException($"neznámý hrdina '{field}'");

    public static string UpgradeId(string field) =>
        Catalog.Upgrades.ContainsKey(field) ? field : throw new ProtocolException($"neznámé vylepšení '{field}'");

    public static string AbilityId(string field) =>
        Catalog.Heroes.Values.Any(h => h.AbilityId == field)
            ? field
            : throw new ProtocolException($"neznámá schopnost '{field}'");

    /// <summary>Hodnota z pevně daného výčtu.</summary>
    public static string OneOf(string field, params string[] allowed) =>
        allowed.Contains(field) ? field : throw new ProtocolException($"neplatná hodnota '{field}'");

    public static bool IsDataHash(string s) =>
        s.Length == 16 && s.All(c => char.IsAsciiDigit(c) || c is >= 'a' and <= 'f');

    /// <summary>Kontroluje, že zpráva má přesně daný počet polí (bez příkazu).</summary>
    public static void Count(string[] fields, int expected, string command)
    {
        if (fields.Length != expected)
            throw new ProtocolException($"{command}: čekáno {expected} polí, přišlo {fields.Length}");
    }
}
