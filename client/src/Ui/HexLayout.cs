using Agon.Net;
using Godot;

namespace Agon.Ui;

/// <summary>
/// Převod polí na pixely a paleta z GDD. Vzorce jsou z přílohy A (špičkou nahoru):
/// x = w(q + r/2), y = 1.5Rr, kde w = sqrt(3)R.
/// </summary>
public static class HexLayout
{
    public const float Radius = 40f;

    public static float Width => Mathf.Sqrt(3f) * Radius;

    public static Vector2 ToPixel(Hex h) => new(Width * (h.Q + h.R / 2f), 1.5f * Radius * h.R);

    public static Hex FromPixel(Vector2 p)
    {
        double r = p.Y / (1.5f * Radius);
        double q = p.X / Width - r / 2.0;
        return Hex.Round(q, r);
    }

    /// <summary>Šest rohů pole kolem středu.</summary>
    public static Vector2[] Corners(Vector2 centre, float scale = 1f)
    {
        var pts = new Vector2[6];
        for (int i = 0; i < 6; i++)
        {
            float angle = Mathf.DegToRad(60f * i - 90f);
            pts[i] = centre + new Vector2(Mathf.Cos(angle), Mathf.Sin(angle)) * Radius * scale;
        }
        return pts;
    }

    // ---- Paleta z GDD (agongdd.typ) ----
    public static readonly Color Open = new("f6f1e6");
    public static readonly Color Scree = new("ddd0b7");
    public static readonly Color Boulder = new("8e8579");
    public static readonly Color Chasm = new("3c424d");
    public static readonly Color Shrine = new("d9b256");
    public static readonly Color Omphalos = new("5f574e");

    public static readonly Color PlayerA = new("2f6f9f");
    public static readonly Color PlayerB = new("a8443a");

    public static readonly Color Ink = new("22242a");
    public static readonly Color Muted = new("6c7079");
    public static readonly Color Accent = new("8c4a2f");
    public static readonly Color Accent2 = new("2f5d7c");
    public static readonly Color Line = new("a49c92");
    public static readonly Color Tint = new("f4f0e8");
    public static readonly Color Glow = new("f2dfa0");

    /// <summary>Moře za břehem, podklad plochy.</summary>
    public static readonly Color Sea = new("222933");

    /// <summary>Seknutí musí mít jinou barvu, ne jen jiný odstín (§14 GDD).</summary>
    public static readonly Color SliceHighlight = new("d95f3b");
    public static readonly Color ReachHighlight = new("8fb8d6");
    public static readonly Color CollapseWarning = new("c25a4a");

    /// <summary>Barva terénu podle znaku z řetězce terénu (§2).</summary>
    public static Color Of(char terrain) => terrain switch
    {
        '.' => Open,
        's' => Scree,
        'b' => Boulder,
        'c' => Chasm,
        'h' => Shrine,
        'o' => Omphalos,
        _ => Open,
    };

    public static Color PlayerColour(int seat) => seat == 0 ? PlayerA : PlayerB;
}
