namespace Agon.Net;

/// <summary>
/// Pole plochy v axiálních souřadnicích (q, r), třetí souřadnice s = -q - r (protokol §2).
/// Jen geometrie pro zobrazení a kontrolu vstupu; pravidla hry počítá server.
/// </summary>
public readonly record struct Hex(int Q, int R)
{
    public int S => -Q - R;

    /// <summary>Vzdálenost od středu plochy (0,0).</summary>
    public int Length => Math.Max(Math.Abs(Q), Math.Max(Math.Abs(R), Math.Abs(S)));

    public int DistanceTo(Hex other) => (this - other).Length;

    public bool OnBoard(int radius) => Length <= radius;

    public static Hex operator +(Hex a, Hex b) => new(a.Q + b.Q, a.R + b.R);
    public static Hex operator -(Hex a, Hex b) => new(a.Q - b.Q, a.R - b.R);

    /// <summary>Šest směrů v pořadí z protokolu: V, SV, SZ, Z, JZ, JV.</summary>
    public static readonly Hex[] Directions =
    [
        new(1, 0), new(1, -1), new(0, -1), new(-1, 0), new(-1, 1), new(0, 1),
    ];

    public IEnumerable<Hex> Neighbours()
    {
        var self = this;
        return Directions.Select(d => self + d);
    }

    /// <summary>
    /// Všechna pole plochy v pořadí řetězce terénu: q vzestupně, pro každé q pak r vzestupně.
    /// </summary>
    public static IEnumerable<Hex> Board(int radius)
    {
        for (int q = -radius; q <= radius; q++)
        {
            int rMin = Math.Max(-radius, -q - radius);
            int rMax = Math.Min(radius, -q + radius);
            for (int r = rMin; r <= rMax; r++) yield return new Hex(q, r);
        }
    }

    /// <summary>Počet polí plochy o daném poloměru: 3·r·(r+1) + 1.</summary>
    public static int CountFor(int radius) => 3 * radius * (radius + 1) + 1;

    /// <summary>Nejbližší pole k zlomkovým souřadnicím (pro převod z pixelů).</summary>
    public static Hex Round(double q, double r)
    {
        double s = -q - r;
        double rq = Math.Round(q), rr = Math.Round(r), rs = Math.Round(s);
        double dq = Math.Abs(rq - q), dr = Math.Abs(rr - r), ds = Math.Abs(rs - s);
        if (dq > dr && dq > ds) rq = -rr - rs;
        else if (dr > ds) rr = -rq - rs;
        return new Hex((int)rq, (int)rr);
    }

    public override string ToString() => $"{Q},{R}";
}
