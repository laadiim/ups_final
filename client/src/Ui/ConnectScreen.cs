using Agon.Net;
using Godot;

namespace Agon.Ui;

/// <summary>
/// Úvodní obrazovka: adresa a port serveru a přezdívka. Vstupy se ověří dřív, než se cokoli
/// pošle (§12.2). Poslední hodnoty si klient pamatuje v user://settings.cfg.
/// </summary>
public partial class ConnectScreen : Control, IScreen
{
    private const string SettingsPath = "user://settings.cfg";

    public Session Session { get; init; } = null!;
    public CommandLine Args { get; init; } = new();

    private LineEdit _host = null!;
    private LineEdit _port = null!;
    private LineEdit _nick = null!;
    private Label _message = null!;
    private Button _connect = null!;
    private Control _main = null!;
    private Control? _rules;

    public override void _Ready()
    {
        SetAnchorsAndOffsetsPreset(LayoutPreset.FullRect);

        var settings = new ConfigFile();
        settings.Load(SettingsPath); // chybějící soubor = výchozí hodnoty

        var column = Ui.Column(12);
        column.AddChild(Ui.Label("AGON", 72, Ui.Heading));
        column.AddChild(Ui.Label("Hrdinové šestiúhelníkového pole", 20, Ui.Quiet));
        column.AddChild(Ui.Gap(20));

        // Volby z příkazové řádky mají přednost před uloženými hodnotami
        _host = Ui.Input(Args.Host ?? (string)settings.GetValue("server", "host", "127.0.0.1"), "adresa serveru", 253);
        _port = Ui.Input(Args.Port ?? (string)settings.GetValue("server", "port", Catalog.DefaultPort.ToString()), "port", 5);
        _nick = Ui.Input(Args.Nick ?? (string)settings.GetValue("player", "nick", ""), "přezdívka", Fields.NickMaxLength);
        column.AddChild(Field("Server", _host));
        column.AddChild(Field("Port", _port));
        column.AddChild(Field("Přezdívka", _nick));
        foreach (var edit in new[] { _host, _port, _nick }) edit.TextSubmitted += _ => OnConnect();

        _message = Ui.Label("", 16, Ui.Warning, wrap: true);
        _message.CustomMinimumSize = new Vector2(440, 0);
        column.AddChild(_message);

        _connect = Ui.Button("Připojit");
        _connect.Pressed += OnConnect;
        column.AddChild(_connect);

        var rules = Ui.Button("Jak hrát");
        rules.Pressed += ShowRules;
        column.AddChild(rules);

        var quit = Ui.Button("Konec");
        quit.Pressed += () => GetTree().Quit();
        column.AddChild(quit);

        _main = Ui.Centred(column);
        AddChild(_main);
        (_nick.Text.Length == 0 ? (Control)_nick : _connect).CallDeferred(Control.MethodName.GrabFocus);
        Refresh();
    }

    private static HBoxContainer Field(string caption, LineEdit edit)
    {
        var row = Ui.Row(12);
        var label = Ui.Label(caption, 18, Ui.Text, HorizontalAlignment.Right);
        label.CustomMinimumSize = new Vector2(110, 0);
        row.AddChild(label);
        row.AddChild(edit);
        return row;
    }

    public void Refresh()
    {
        bool connecting = Session.Link == Link.Connecting;
        _connect.Disabled = connecting;
        _connect.Text = connecting ? "Připojuji…" : "Připojit";
        _message.AddThemeColorOverride("font_color", connecting ? Ui.Quiet : Ui.Warning);
        _message.Text = connecting
            ? $"Připojuji se k {Session.Host}:{Session.Port}…"
            : Session.DisconnectReason ?? "";
    }

    private void OnConnect()
    {
        if (Session.Link == Link.Connecting) return;
        string host = _host.Text.Trim(), nick = _nick.Text.Trim();
        string? error = Session.ValidateInput(host, _port.Text, nick, out int port);
        if (error is not null)
        {
            _message.AddThemeColorOverride("font_color", Ui.Warning);
            _message.Text = error;
            return;
        }

        var settings = new ConfigFile();
        settings.SetValue("server", "host", host);
        settings.SetValue("server", "port", port.ToString());
        settings.SetValue("player", "nick", nick);
        settings.Save(SettingsPath);

        Session.Connect(host, port, nick);
    }

    private void ShowRules()
    {
        _main.Visible = false;
        _rules = new HowToPlay();
        ((HowToPlay)_rules).ReturnPressed += () =>
        {
            _rules?.QueueFree();
            _rules = null;
            _main.Visible = true;
        };
        AddChild(_rules);
    }
}
