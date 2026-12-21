using Agon.Net;
using Godot;

namespace Agon.Ui;

/// <summary>
/// Stav kolem plochy: přezdívky obou hráčů, kdo je na tahu, zdraví, body pohybu, seknutí,
/// odpočet zřícení břehu, záznam událostí, tlačítka akcí a nabídka vylepšení.
/// </summary>
public partial class Hud : CanvasLayer
{
    public Session Session { get; init; } = null!;
    public GameModel Model { get; init; } = null!;

    private Label _status = null!;
    private Label _turnBanner = null!;
    private readonly Label[] _side = new Label[2];
    private Label _log = null!;
    private Button _endTurn = null!;
    private Button _ability = null!;
    private Button _leave = null!;
    private ConfirmationDialog _confirmLeave = null!;
    private Control _matchInfo = null!;

    private PanelContainer _offerPanel = null!;
    private VBoxContainer _offerBox = null!;
    private Label _offerTitle = null!;
    private Offer? _offerShown;
    private int _offerPicksShown;

    private readonly Queue<string> _lines = new();

    public event Action? EndTurnPressed;
    public event Action? AbilityPressed;

    public override void _Ready()
    {
        var info = new Control { MouseFilter = Control.MouseFilterEnum.Ignore };
        info.SetAnchorsAndOffsetsPreset(Control.LayoutPreset.FullRect);
        AddChild(info);
        _matchInfo = info;

        // Vše je ukotveno explicitně (kotva + odsazení), ať drží při jakékoli velikosti okna
        _status = MakeLabel(info, new Vector2(0, 0), new Vector2(16, 12), new Vector2(400, 50), 17);
        _turnBanner = MakeLabel(info, new Vector2(0, 0), new Vector2(16, 62), new Vector2(560, 34), 22);
        _side[0] = MakeLabel(info, new Vector2(0, 0), new Vector2(16, 112), new Vector2(330, 200), 14);
        _side[1] = MakeLabel(info, new Vector2(1, 0), new Vector2(-346, 112), new Vector2(330, 200), 14);
        _side[1].HorizontalAlignment = HorizontalAlignment.Right;

        _log = MakeLabel(info, new Vector2(0, 1), new Vector2(16, -210), new Vector2(460, 200), 13);
        _log.VerticalAlignment = VerticalAlignment.Bottom;
        _log.ClipText = true;
        _log.Modulate = new Color(1, 1, 1, 0.8f);

        _endTurn = new Button { Text = "Konec tahu" };
        Anchor(_endTurn, new Vector2(1, 1), new Vector2(-146, -54), new Vector2(130, 38));
        _endTurn.Pressed += () => EndTurnPressed?.Invoke();
        AddChild(_endTurn);

        _ability = new Button { Text = "Schopnost", ToggleMode = true };
        Anchor(_ability, new Vector2(1, 1), new Vector2(-388, -54), new Vector2(230, 38));
        _ability.Pressed += () => AbilityPressed?.Invoke();
        AddChild(_ability);

        _leave = new Button { Text = "Opustit hru" };
        Anchor(_leave, new Vector2(1, 0), new Vector2(-146, 12), new Vector2(130, 34));
        _leave.Pressed += () => _confirmLeave.PopupCentered();
        AddChild(_leave);

        _confirmLeave = new ConfirmationDialog
        {
            Title = "Opustit hru",
            DialogText = "Opuštění rozehrané hry je kontumační prohra. Opravdu odejít?",
            OkButtonText = "Odejít",
            CancelButtonText = "Zůstat",
        };
        _confirmLeave.Confirmed += () => Session.Leave();
        AddChild(_confirmLeave);

        BuildOfferPanel();
    }

    /// <summary>Ukotví prvek k bodu rodiče (0–1 v každé ose) s odsazením a pevnou velikostí.</summary>
    private static void Anchor(Control c, Vector2 anchor, Vector2 offset, Vector2 size)
    {
        c.AnchorLeft = c.AnchorRight = anchor.X;
        c.AnchorTop = c.AnchorBottom = anchor.Y;
        c.OffsetLeft = offset.X;
        c.OffsetTop = offset.Y;
        c.OffsetRight = offset.X + size.X;
        c.OffsetBottom = offset.Y + size.Y;
    }

    private static Label MakeLabel(Control parent, Vector2 anchor, Vector2 offset, Vector2 size, int fontSize)
    {
        var label = new Label { MouseFilter = Control.MouseFilterEnum.Ignore };
        Anchor(label, anchor, offset, size);
        label.AddThemeFontSizeOverride("font_size", fontSize);
        parent.AddChild(label);
        return label;
    }

    private void BuildOfferPanel()
    {
        _offerPanel = new PanelContainer { Visible = false, CustomMinimumSize = new Vector2(460, 0) };
        _offerPanel.AddThemeStyleboxOverride("panel", Ui.Box(Ui.PanelFill, HexLayout.Glow, 2));
        _offerPanel.SetAnchorsPreset(Control.LayoutPreset.Center);
        _offerPanel.GrowHorizontal = Control.GrowDirection.Both;
        _offerPanel.GrowVertical = Control.GrowDirection.Both;

        _offerBox = Ui.Column(8);
        _offerTitle = Ui.Label("", 18, Ui.Heading, HorizontalAlignment.Left, wrap: true);
        _offerBox.AddChild(_offerTitle);
        _offerPanel.AddChild(_offerBox);
        AddChild(_offerPanel);
    }

    public void Log(string line)
    {
        _lines.Enqueue(line);
        while (_lines.Count > 10) _lines.Dequeue();
        _log.Text = string.Join("\n", _lines);
    }

    public void Sync(bool abilityMode)
    {
        var m = Model;
        _leave.Visible = Session.Place == Place.Game && Session.MatchResult is null;
        _matchInfo.Visible = m.HasSnapshot;
        _endTurn.Visible = _ability.Visible = m.HasSnapshot;
        if (!m.HasSnapshot)
        {
            _offerPanel.Visible = false;
            return;
        }

        string collapse = m.TurnsUntilCollapse switch
        {
            null => "břeh už se nezřítí",
            0 => "břeh se zřítí na konci tohoto tahu",
            1 => "břeh se zřítí na konci příštího tahu",
            var t => $"břeh se zřítí za {t} tahů",
        };
        _status.Text =
            $"Kolo {m.RoundNumber}   ·   {m.NickOf(0)} {m.Wins[0]} : {m.Wins[1]} {m.NickOf(1)}   (do {m.WinsNeeded})\n"
            + $"Tah {m.Turn} z {Catalog.DeadlineTurn}   ·   {collapse}";

        (string text, Color colour) banner = m switch
        {
            { Phase: MatchPhase.Over } => ("Zápas skončil", Ui.Heading),
            { RoundOver: true, LastRound: { Winner: null } } => ("Remíza – kolo se bude opakovat", Ui.Heading),
            { RoundOver: true, LastRound: { Winner: { } w } } => ($"Kolo vyhrál {m.NickOf(w)}", Ui.PlayerText(w)),
            { RoundOver: true } => ("Kolo skončilo", Ui.Heading),
            _ when m.Active == m.MySeat => ("Jste na tahu", Ui.PlayerText(m.MySeat)),
            _ => ($"Na tahu je {m.NickOf(m.Active)}", Ui.PlayerText(m.Active)),
        };
        if (m.OpponentChoosing && m.Offers.Count == 0) banner = ("Soupeř vybírá vylepšení…", Ui.Quiet);
        _turnBanner.Text = banner.text;
        _turnBanner.AddThemeColorOverride("font_color", banner.colour);

        for (int seat = 0; seat < 2; seat++)
        {
            _side[seat].Text = Describe(m, seat);
            _side[seat].AddThemeColorOverride("font_color", Ui.PlayerText(seat));
        }

        var me = m.Heroes[m.MySeat];
        bool canMove = Session.CanMove;
        _endTurn.Disabled = !canMove;
        _ability.Disabled = !canMove || m.Options is not { AbilityUsable: true };
        _ability.SetPressedNoSignal(abilityMode && !_ability.Disabled);
        _ability.Text = me.CooldownRemaining > 0
            ? $"{me.Info.AbilityName} ({me.CooldownRemaining})"
            : me.Info.AbilityName;
        _ability.TooltipText = me.Info.AbilityText;

        SyncOffer();
    }

    private static string Describe(GameModel m, int seat)
    {
        var hero = m.Heroes[seat];
        var player = m.Players[seat];
        string who = m.NickOf(seat) + (seat == m.MySeat ? " (vy)" : "");
        if (!player.Online) who += " – nedostupný";

        var lines = new List<string>
        {
            who,
            $"{hero.Info.Name}, {hero.Info.Epithet}",
            $"zdraví {Mathf.Max(hero.Hp, 0)}/{hero.MaxHp}",
            m.Active == seat && !m.RoundOver
                ? $"body pohybu {hero.Mp}   ·   seknutí {m.SlicesUsed}/{m.SliceCap}"
                : $"body pohybu {hero.MpPerTurn} za tah",
            hero.CooldownRemaining > 0
                ? $"{hero.Info.AbilityName}: přebíjí se ({hero.CooldownRemaining})"
                : $"{hero.Info.AbilityName}: připravena",
        };
        if (hero.Parity is { } parity) lines.Add(parity == "heel" ? "parita: Pata" : "parita: Ichór");
        if (hero.Petrified) lines.Add("zkamenělý: příští tah bez pohybu");
        if (hero.Upgrades.Count > 0)
            lines.Add("vylepšení: " + string.Join(", ", hero.Upgrades.Select(Catalog.UpgradeName)));
        return string.Join("\n", lines);
    }

    private void SyncOffer()
    {
        var offer = Model.Offers.FirstOrDefault();
        if (offer is null)
        {
            _offerPanel.Visible = false;
            _offerShown = null;
            return;
        }
        if (offer == _offerShown && offer.Picks == _offerPicksShown && _offerPanel.Visible)
        {
            foreach (var b in _offerBox.GetChildren().OfType<Button>()) b.Disabled = Session.ActionPending;
            return;
        }

        _offerShown = offer;
        _offerPicksShown = offer.Picks;
        foreach (var child in _offerBox.GetChildren().Skip(1)) child.QueueFree();

        string reason = offer.Reason switch
        {
            "shrine" => "Svatyně",
            "round_won" => "Vyhrané kolo",
            _ => "Prohrané kolo",
        };
        _offerTitle.Text = $"{reason}: vyberte vylepšení (zbývá {offer.Picks})";

        foreach (var id in offer.Choices)
        {
            var info = Catalog.Upgrade(id);
            var button = new Button
            {
                Text = $"{info.Name}\n{info.Text}",
                CustomMinimumSize = new Vector2(420, 0),
                Alignment = HorizontalAlignment.Left,
                AutowrapMode = TextServer.AutowrapMode.WordSmart,
                Disabled = Session.ActionPending,
            };
            var taken = offer;
            button.Pressed += () => Session.Take(taken, id);
            _offerBox.AddChild(button);
        }
        _offerPanel.Visible = true;
    }
}
