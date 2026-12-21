using Agon.Net;
using Godot;

namespace Agon.Ui;

/// <summary>
/// Obrazovka jedné hry: výběr hrdinů, plocha, panel stavu a výsledek zápasu. Kliknutí
/// převádí na požadavky <see cref="Session"/>; ta pošle jen tahy, které server uvedl v OPTIONS.
/// </summary>
public partial class GameScreen : Node, IScreen
{
    public Session Session { get; init; } = null!;
    public GameModel Model { get; init; } = null!;

    private BoardView _board = null!;
    private Hud _hud = null!;
    private HeroPick _pick = null!;
    private CanvasLayer? _result;
    private bool _hadSnapshot;
    private int _lastRound = -1;

    public override void _Ready()
    {
        _board = new BoardView { Name = "Board", Model = Model, Session = Session };
        AddChild(_board);

        _hud = new Hud { Name = "Hud", Session = Session, Model = Model };
        AddChild(_hud);

        _pick = new HeroPick { Name = "Pick", Session = Session, Model = Model };
        AddChild(_pick);

        _board.HexClicked += OnHexClicked;
        _hud.EndTurnPressed += () =>
        {
            _board.AbilityMode = false;
            Session.EndTurn();
        };
        _hud.AbilityPressed += () =>
        {
            _board.AbilityMode = !_board.AbilityMode && Session.CanMove && Model.Options is { AbilityUsable: true };
            Refresh();
        };

        GetViewport().SizeChanged += CentreBoard;
        CentreBoard();
        Refresh();
    }

    public override void _ExitTree() => GetViewport().SizeChanged -= CentreBoard;

    private void CentreBoard() => _board.Position = GetViewport().GetVisibleRect().Size / 2f + new Vector2(0, 24);

    public void Refresh()
    {
        while (Session.GameLog.TryDequeue(out var line)) _hud.Log(line);

        // První snímek a nové kolo (nová mapa) přesunou žetony bez animace
        bool jump = !_hadSnapshot || Model.RoundNumber != _lastRound;
        _hadSnapshot = Model.HasSnapshot;
        _lastRound = Model.RoundNumber;

        _board.Visible = Model.HasSnapshot;
        _board.Refresh(animate: !jump);
        _hud.Sync(_board.AbilityMode);
        _pick.Sync();

        if (Session.MatchResult is { } result && Session.FinishedGame == Model && _result is null)
        {
            _result = new MatchResultView { Name = "Result", Result = result, Session = Session };
            AddChild(_result);
        }
    }

    private void OnHexClicked(Hex hex)
    {
        if (!Session.CanMove || Model.Options is not { } o) return;

        if (_board.AbilityMode)
        {
            if (!o.AbilityTargets.Contains(hex)) return;
            _board.AbilityMode = false;
            Session.Ability(hex);
            return;
        }

        // Krok na sousední pole, u Persea případně průchod balvanem
        if (o.Steps.Contains(hex)) Session.Step(hex);
        else if (o.Phases.Contains(hex)) Session.PhaseThrough(hex);
    }
}

/// <summary>
/// Výběr hrdinů (§8): karty hrdinů z PICK_TURN. Vybírat smí jen hráč, který je na řadě;
/// druhý vidí, z čeho se vybírá a co už je vybráno.
/// </summary>
public partial class HeroPick : CanvasLayer
{
    public Session Session { get; init; } = null!;
    public GameModel Model { get; init; } = null!;

    private Control _root = null!;
    private Label _header = null!;
    private Label _sub = null!;
    private HBoxContainer _cards = null!;
    private string _shownKey = "";

    public override void _Ready()
    {
        _root = new Control { MouseFilter = Control.MouseFilterEnum.Ignore };
        _root.SetAnchorsAndOffsetsPreset(Control.LayoutPreset.FullRect);
        AddChild(_root);

        var column = Ui.Column(14);
        _header = Ui.Label("", 30, Ui.Heading);
        _sub = Ui.Label("", 16, Ui.Quiet, wrap: true);
        _sub.CustomMinimumSize = new Vector2(900, 0);
        column.AddChild(_header);
        column.AddChild(_sub);
        _cards = Ui.Row(16);
        column.AddChild(_cards);

        var centred = Ui.Centred(column);
        centred.MouseFilter = Control.MouseFilterEnum.Ignore;
        _root.AddChild(centred);
    }

    public void Sync()
    {
        _root.Visible = !Model.HasSnapshot;
        if (!_root.Visible) return;

        int me = Model.MySeat;
        string opponent = Model.NickOf(Model.OpponentSeat);
        string picks = string.Join("   ·   ", Enumerable.Range(0, 2)
            .Where(s => Model.Picked[s] is not null)
            .Select(s => $"{Model.NickOf(s)}: {Catalog.HeroName(Model.Picked[s])}"));

        if (Model.Players[Model.OpponentSeat].Nick.Length == 0)
        {
            _header.Text = "Čekání na soupeře…";
            _sub.Text = "";
        }
        else if (Model.PickSeat == me)
        {
            _header.Text = "Vyberte svého hrdinu";
            _header.AddThemeColorOverride("font_color", Ui.PlayerText(me));
            _sub.Text = (me == 0 ? "Vybíráte první a zahájíte první kolo." : "Vybíráte druhý; stejného hrdinu jako soupeř mít nelze.")
                        + (picks.Length > 0 ? $"\n{picks}" : "");
        }
        else if (Model.PickSeat is { } other)
        {
            _header.Text = $"Vybírá {Model.NickOf(other)}…";
            _header.AddThemeColorOverride("font_color", Ui.PlayerText(other));
            _sub.Text = $"Hrajete proti {opponent}." + (picks.Length > 0 ? $"\n{picks}" : "");
        }
        else
        {
            _header.Text = "Kolo začíná…";
            _sub.Text = picks;
        }

        bool mine = Model.PickSeat == me;
        string key = $"{mine}|{Session.ActionPending}|{string.Join(",", Model.PickOffered)}";
        if (key == _shownKey) return;
        _shownKey = key;

        foreach (var child in _cards.GetChildren()) child.QueueFree();
        foreach (var id in Model.PickOffered) _cards.AddChild(Card(Catalog.Hero(id), mine && !Session.ActionPending));
    }

    private PanelContainer Card(HeroInfo hero, bool canPick)
    {
        var body = Ui.Column(6);
        body.CustomMinimumSize = new Vector2(270, 0);
        body.AddChild(Ui.Label(hero.Name, 26, Ui.Text, HorizontalAlignment.Left));
        body.AddChild(Ui.Label(hero.Epithet, 15, Ui.Quiet, HorizontalAlignment.Left));
        body.AddChild(Ui.Label(hero.Archetype, 13, Ui.Quiet with { A = 0.7f }, HorizontalAlignment.Left));
        body.AddChild(new HSeparator());
        body.AddChild(Ui.Label($"Pasivní · {hero.PassiveName}", 15, Ui.Heading, HorizontalAlignment.Left, wrap: true));
        body.AddChild(Ui.Label(hero.PassiveText, 14, Ui.Text with { A = 0.85f }, HorizontalAlignment.Left, wrap: true));
        body.AddChild(Ui.Label($"Schopnost · {hero.AbilityName}", 15, Ui.Heading, HorizontalAlignment.Left, wrap: true));
        body.AddChild(Ui.Label(hero.AbilityText, 14, Ui.Text with { A = 0.85f }, HorizontalAlignment.Left, wrap: true));
        body.AddChild(new Control { SizeFlagsVertical = Control.SizeFlags.ExpandFill, CustomMinimumSize = new Vector2(0, 8) });

        var pick = Ui.Button($"Vybrat: {hero.Name}", 260);
        pick.Disabled = !canPick;
        string id = hero.Id;
        pick.Pressed += () => Session.Pick(id);
        body.AddChild(pick);
        return Ui.Panel(body);
    }
}

/// <summary>Výsledek zápasu nad plochou posledního kola. Pohltí kliknutí, ať se pod ním nedá hrát.</summary>
public partial class MatchResultView : CanvasLayer
{
    public Net.MatchResult Result { get; init; } = null!;
    public Session Session { get; init; } = null!;

    public override void _Ready()
    {
        Layer = 10;
        var r = Result;
        bool won = r.Winner == r.MySeat;

        var dim = new ColorRect { Color = HexLayout.Sea with { A = 0.72f }, MouseFilter = Control.MouseFilterEnum.Stop };
        dim.SetAnchorsAndOffsetsPreset(Control.LayoutPreset.FullRect);
        AddChild(dim);

        var column = Ui.Column(12);
        column.CustomMinimumSize = new Vector2(440, 0);
        column.AddChild(Ui.Label(won ? "Vítězství!" : "Porážka", 40, Ui.PlayerText(r.Winner)));
        column.AddChild(Ui.Label($"Zápas vyhrál {r.Nicks[r.Winner]}", 22, Ui.Text));
        column.AddChild(Ui.Label($"{r.Nicks[0]} {r.Wins0} : {r.Wins1} {r.Nicks[1]}", 20, Ui.Text));
        if (r.Reason == "forfeit")
            column.AddChild(Ui.Label(won ? "Soupeř hru vzdal nebo se nevrátil." : "Kontumační prohra.", 16, Ui.Quiet));
        column.AddChild(Ui.Gap(12));

        var back = Ui.Button("Zpět do lobby");
        back.Pressed += () => Session.DismissMatchResult();
        column.AddChild(back);

        AddChild(Ui.Centred(Ui.Panel(column, HexLayout.PlayerColour(r.Winner), 3)));
        back.CallDeferred(Control.MethodName.GrabFocus);
    }
}
