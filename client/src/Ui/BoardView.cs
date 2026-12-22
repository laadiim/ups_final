using Agon.Net;
using Godot;

namespace Agon.Ui;

/// <summary>
/// Kreslí plochu podle posledního stavu od serveru. Všech 61 polí jde jedním _Draw místo
/// 61 scén; zásah myší počítá přesný převod z <see cref="HexLayout"/>.
///
/// Zvýrazněné kroky, seknutí, náhledy poškození i cíle schopnosti jsou přesně to, co server
/// poslal v OPTIONS. Klient sám nic nepočítá.
/// </summary>
public partial class BoardView : Node2D
{
    private readonly HeroToken[] _tokens = new HeroToken[2];
    private Hex? _hovered;

    public GameModel Model { get; set; } = null!;
    public Session Session { get; set; } = null!;

    /// <summary>Hráč kliknul na pole. Co to znamená, rozhodne <see cref="GameScreen"/>.</summary>
    public event Action<Hex>? HexClicked;

    /// <summary>Kliknutí vybírá cíl schopnosti místo kroku.</summary>
    public bool AbilityMode { get; set; }

    public override void _Ready()
    {
        for (int i = 0; i < 2; i++)
        {
            _tokens[i] = new HeroToken { Name = $"Hero{i}", Visible = false };
            AddChild(_tokens[i]);
        }
    }

    public void Refresh(bool animate = true)
    {
        bool show = Model.HasSnapshot;
        for (int i = 0; i < 2; i++)
        {
            _tokens[i].Visible = show;
            if (show) _tokens[i].Sync(Model.Heroes[i], i == Model.Active && !Model.RoundOver, animate);
        }
        if (Options is null) AbilityMode = false;
        QueueRedraw();
    }

    /// <summary>Možnosti, které se mají ukázat: jen když hráč smí právě táhnout.</summary>
    private Options? Options => Session.CanMove ? Model.Options : null;

    public override void _Draw()
    {
        if (!Model.HasSnapshot) return;

        foreach (var (hex, terrain) in Model.Terrain)
        {
            var corners = HexLayout.Corners(HexLayout.ToPixel(hex));
            DrawColoredPolygon(corners, HexLayout.Of(terrain));
            DrawOutline(corners, HexLayout.Line, 1f);
        }

        DrawShrines();
        DrawMarkers();
        DrawCollapseWarning();

        if (Options is { } o)
        {
            if (AbilityMode)
            {
                foreach (var hex in o.AbilityTargets)
                    DrawOutline(HexLayout.Corners(HexLayout.ToPixel(hex), 0.80f), HexLayout.Accent2, 3.5f);
            }
            else
            {
                foreach (var hex in o.Steps.Except(o.Slices).Concat(o.Phases))
                    DrawColoredPolygon(HexLayout.Corners(HexLayout.ToPixel(hex), 0.86f),
                        HexLayout.ReachHighlight with { A = 0.45f });
                foreach (var hex in o.Slices)
                {
                    var corners = HexLayout.Corners(HexLayout.ToPixel(hex), 0.86f);
                    DrawColoredPolygon(corners, HexLayout.SliceHighlight with { A = 0.55f });
                    DrawOutline(corners, HexLayout.SliceHighlight, 2.5f);
                }
                DrawHoverPreview(o);
            }
        }
    }

    private void DrawOutline(Vector2[] corners, Color colour, float width)
    {
        var loop = new Vector2[corners.Length + 1];
        corners.CopyTo(loop, 0);
        loop[^1] = corners[0];
        DrawPolyline(loop, colour, width);
    }

    /// <summary>Získaná svatyně má kroužek v barvě hráče, který ji získal.</summary>
    private void DrawShrines()
    {
        foreach (var (hex, owner) in Model.Shrines)
        {
            if (owner is not { } seat) continue;
            DrawArc(HexLayout.ToPixel(hex), HexLayout.Radius * 0.72f, 0, Mathf.Tau, 36,
                HexLayout.PlayerColour(seat), 3f, true);
        }
    }

    private void DrawMarkers()
    {
        foreach (var (hex, kind, owner) in Model.Markers)
        {
            var c = HexLayout.ToPixel(hex);
            var colour = HexLayout.PlayerColour(owner);
            if (kind == "snare")
            {
                float d = HexLayout.Radius * 0.3f;
                DrawLine(c + new Vector2(-d, -d), c + new Vector2(d, d), colour, 3f, true);
                DrawLine(c + new Vector2(-d, d), c + new Vector2(d, -d), colour, 3f, true);
            }
            else DrawCircle(c, 5f, colour);
        }
    }

    /// <summary>Prstenec, který padne, je vyznačen tah předem: termín, ne past.</summary>
    private void DrawCollapseWarning()
    {
        if (Model.TurnsUntilCollapse is not (0 or 1) || Model.SurvivingRadius <= 1 || Model.RoundOver) return;
        foreach (var hex in Model.Terrain.Keys.Where(h => h.Length == Model.SurvivingRadius))
            DrawOutline(HexLayout.Corners(HexLayout.ToPixel(hex), 0.92f), HexLayout.CollapseWarning, 3f);
    }

    /// <summary>Najetí na pole seknutí ukáže poškození a šipku odhozu podle PREVIEW ze serveru.</summary>
    private void DrawHoverPreview(Options o)
    {
        if (_hovered is not { } hex || !o.Previews.TryGetValue(hex, out var preview)) return;

        var enemy = Model.Heroes[Model.OpponentSeat];
        var from = HexLayout.ToPixel(enemy.Position);
        var to = HexLayout.ToPixel(preview.EnemyEnds);
        if (preview.EnemyEnds != enemy.Position) DrawArrow(from, to, HexLayout.Accent2);

        if (preview.Slam > 0 || preview.Fell)
        {
            var impact = preview.Fell ? to : from;
            DrawArc(impact, HexLayout.Radius * 0.7f, 0, Mathf.Tau, 32, HexLayout.CollapseWarning, 2.5f, true);
        }

        string text = preview.Fell ? $"{preview.Wound}  fall" : preview.Wound.ToString();
        var at = HexLayout.ToPixel(hex) + new Vector2(-40, -HexLayout.Radius * 0.15f);
        DrawString(ThemeDB.FallbackFont, at, text, HorizontalAlignment.Center, 80, 22, HexLayout.Ink);
    }

    private void DrawArrow(Vector2 from, Vector2 to, Color colour)
    {
        var dir = (to - from).Normalized();
        var start = from + dir * HexLayout.Radius * 0.4f;
        var end = to - dir * HexLayout.Radius * 0.4f;
        DrawLine(start, end, colour, 3f, true);
        foreach (float a in new[] { 2.6f, -2.6f })
            DrawLine(end, end + dir.Rotated(a) * 11f, colour, 3f, true);
    }

    // ---- Vstup ----

    public override void _UnhandledInput(InputEvent @event)
    {
        if (!Model.HasSnapshot || !Visible) return;

        switch (MakeInputLocal(@event))
        {
            case InputEventMouseMotion motion:
            {
                var hex = HexLayout.FromPixel(motion.Position);
                Hex? next = Model.Terrain.ContainsKey(hex) ? hex : null;
                if (next != _hovered)
                {
                    _hovered = next;
                    QueueRedraw();
                }
                break;
            }
            case InputEventMouseButton { Pressed: true, ButtonIndex: MouseButton.Left } click:
            {
                var hex = HexLayout.FromPixel(click.Position);
                if (Model.Terrain.ContainsKey(hex)) HexClicked?.Invoke(hex);
                break;
            }
            case InputEventMouseButton { Pressed: true, ButtonIndex: MouseButton.Right }:
                if (AbilityMode)
                {
                    AbilityMode = false;
                    QueueRedraw();
                }
                break;
        }
    }
}
