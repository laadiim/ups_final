using Agon.Net;
using Godot;

namespace Agon.Ui;

/// <summary>
/// Vrstva nad všemi obrazovkami: pruh s nedostupností serveru nebo soupeře (zadání: klient
/// to musí vždy ukazovat) a krátké hlášky ze <see cref="Session.Notices"/>.
/// </summary>
public partial class StatusOverlay : CanvasLayer
{
    public Session Session { get; init; } = null!;

    private PanelContainer _banner = null!;
    private Label _bannerText = null!;
    private Button _cancel = null!;
    private VBoxContainer _toasts = null!;
    private readonly List<(Control Node, double Until)> _live = [];

    public override void _Ready()
    {
        Layer = 20;

        var column = Ui.Column(8);
        column.SetAnchorsAndOffsetsPreset(Control.LayoutPreset.CenterTop);
        column.Position = new Vector2(-270, 10);
        column.CustomMinimumSize = new Vector2(540, 0);
        column.MouseFilter = Control.MouseFilterEnum.Ignore;
        AddChild(column);

        var row = Ui.Row(16);
        _bannerText = Ui.Label("", 18, Ui.Text, wrap: true);
        _bannerText.CustomMinimumSize = new Vector2(400, 0);
        row.AddChild(_bannerText);
        _cancel = new Button { Text = "Zrušit" };
        _cancel.Pressed += () => Session.Abandon();
        row.AddChild(_cancel);

        _banner = new PanelContainer { Visible = false };
        var box = Ui.Box(new Color("5a2b25"), Ui.Warning, 2);
        box.SetContentMarginAll(12);
        _banner.AddThemeStyleboxOverride("panel", box);
        _banner.AddChild(row);
        column.AddChild(_banner);

        _toasts = Ui.Column(6);
        _toasts.MouseFilter = Control.MouseFilterEnum.Ignore;
        column.AddChild(_toasts);
    }

    /// <summary>Volá se každý snímek: odpočty se mění i bez zpráv ze sítě.</summary>
    public void Tick()
    {
        UpdateBanner();
        UpdateToasts();
    }

    private void UpdateBanner()
    {
        string? text = null;
        bool cancel = false;

        if (Session.Link == Link.Reconnecting)
        {
            text = $"Server je nedostupný, obnovuji spojení… (ještě {Mathf.CeilToInt(Session.ReconnectSecondsLeft)} s)";
            cancel = true;
        }
        else if (Session is { Link: Link.Online, Place: Place.Game, Game: { } g })
        {
            string nick = g.NickOf(g.OpponentSeat);
            text = g.Opponent switch
            {
                OpponentState.Offline =>
                    $"Soupeř {nick} je nedostupný, hra je pozastavena. Čeká se na něj ještě "
                    + $"{Mathf.Max(0, Mathf.CeilToInt(Session.OpponentDeadline - Session.Now))} s.",
                OpponentState.Gone => $"Soupeř {nick} se nevrátil, zápas končí.",
                _ => null,
            };
        }

        _banner.Visible = text is not null;
        if (text is not null) _bannerText.Text = text;
        _cancel.Visible = cancel;
    }

    private void UpdateToasts()
    {
        double now = Session.Now;
        while (Session.Notices.TryDequeue(out var notice))
        {
            // Hlášku o výpadku serveru už ukazuje pruh
            if (notice.StartsWith("Server je nedostupný")) continue;
            var label = Ui.Label(notice, 16, Ui.Text, wrap: true);
            var panel = new PanelContainer { MouseFilter = Control.MouseFilterEnum.Ignore };
            var box = Ui.Box(Ui.PanelFill with { A = 0.94f }, Ui.Quiet with { A = 0.5f });
            box.SetContentMarginAll(10);
            panel.AddThemeStyleboxOverride("panel", box);
            panel.AddChild(label);
            _toasts.AddChild(panel);
            _live.Add((panel, now + 4.5));
        }

        while (_live.Count > 4)
        {
            _live[0].Node.QueueFree();
            _live.RemoveAt(0);
        }
        for (int i = _live.Count - 1; i >= 0; i--)
        {
            if (_live[i].Until > now) continue;
            _live[i].Node.QueueFree();
            _live.RemoveAt(i);
        }
    }
}
