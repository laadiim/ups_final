using Agon.Net;
using Godot;

namespace Agon.Ui;

/// <summary>
/// Hrdina na ploše. Body přebíjení jsou tečky přímo na žetonu a Achillova parita je slovem
/// vedle něj, pro oba hráče a pořád (§14 GDD).
/// </summary>
public partial class HeroToken : Node2D
{
    private HeroView? _hero;
    private bool _isActive;

    public void Sync(HeroView hero, bool isActive, bool animate = true)
    {
        _hero = hero;
        _isActive = isActive;

        var target = HexLayout.ToPixel(hero.Position);
        if (!animate || Position.DistanceTo(target) < 0.5f) Position = target;
        else
            CreateTween()
                .TweenProperty(this, "position", target, 0.16f)
                .SetTrans(Tween.TransitionType.Sine);

        QueueRedraw();
    }

    public override void _Draw()
    {
        if (_hero is null || _hero.HeroId.Length == 0) return;

        var font = ThemeDB.FallbackFont;
        var colour = HexLayout.PlayerColour(_hero.Seat);
        float r = HexLayout.Radius * 0.56f;

        if (_isActive) DrawArc(Vector2.Zero, r + 5f, 0, Mathf.Tau, 48, HexLayout.Glow, 3f, true);

        DrawCircle(Vector2.Zero, r, _hero.Petrified ? colour.Lerp(HexLayout.Boulder, 0.6f) : colour);
        DrawArc(Vector2.Zero, r, 0, Mathf.Tau, 40, HexLayout.Ink with { A = 0.45f }, 1.5f, true);

        DrawString(font, new Vector2(-r, 6f), _hero.Info.Name[..1], HorizontalAlignment.Center, r * 2f, 20,
            Colors.White);

        string hp = $"{Mathf.Max(_hero.Hp, 0)}/{_hero.MaxHp}";
        DrawString(font, new Vector2(-30f, r + 24f), hp, HorizontalAlignment.Center, 60f, 12, HexLayout.Ink);

        DrawCooldownPips(r);

        string? state = _hero.Parity switch
        {
            "heel" => "Pata",
            "ichor" => "Ichór",
            _ => null,
        };
        if (_hero.Petrified) state = state is null ? "zkamenělý" : $"{state}, zkamenělý";
        if (state is not null)
            DrawString(font, new Vector2(-50f, r + 40f), state, HorizontalAlignment.Center, 100f, 13,
                _hero.Parity == "ichor" ? HexLayout.Accent2 : HexLayout.CollapseWarning);
    }

    /// <summary>Zbývající tahy přebíjení jako tečky nad hrdinou.</summary>
    private void DrawCooldownPips(float r)
    {
        if (_hero is null) return;
        int total = _hero.Cooldown;
        int left = _hero.CooldownRemaining;
        if (total <= 0) return;

        const float gap = 7f;
        float startX = -(total - 1) * gap * 0.5f;
        for (int i = 0; i < total; i++)
        {
            var at = new Vector2(startX + i * gap, -r - 10f);
            DrawCircle(at, 2.6f, i >= left ? HexLayout.Glow : HexLayout.Muted);
        }
    }
}
