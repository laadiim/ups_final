using Agon.Net;
using Godot;

namespace Agon.Ui;

/// <summary>Obrazovka, kterou <see cref="App"/> obnoví po každé změně stavu relace.</summary>
public interface IScreen
{
    void Refresh();
}

/// <summary>
/// Kořen klienta. Vlastní <see cref="Session"/>, každý snímek ji nechá zpracovat síť
/// (<see cref="Session.Poll"/> nikdy nečeká) a podle jejího stavu ukazuje obrazovku:
/// připojení, lobby, nebo hru. Výpadky a hlášky ukazuje vrstva <see cref="StatusOverlay"/>
/// nad vším ostatním.
/// </summary>
public partial class App : Node
{
    private enum Screen { None, Connect, Lobby, Game }

    private Session _session = null!;
    private ClientLog _log = null!;
    private CommandLine _args = null!;
    private StatusOverlay _overlay = null!;

    private Node? _screen;
    private Screen _kind = Screen.None;
    private GameModel? _screenGame;
    private int _seenRevision = -1;

    public override void _Ready()
    {
        _log = new ClientLog();
        _log.Write("klient spuštěn");
        _session = new Session { Log = _log.Write };

        _overlay = new StatusOverlay { Name = "Status", Session = _session };
        AddChild(_overlay);

        _args = CommandLine.Parse();
        if (_args.Autoplay) AddChild(new Autoplay { Name = "Autoplay", Session = _session, Options = _args });
        if (_args.Connect)
        {
            string? error = Session.ValidateInput(_args.Host ?? "127.0.0.1", _args.Port ?? Catalog.DefaultPort.ToString(),
                _args.Nick ?? "", out int port);
            if (error is null) _session.Connect((_args.Host ?? "127.0.0.1").Trim(), port, _args.Nick!.Trim());
            else _log.Write($"--connect: {error}");
        }
        Route();
    }

    public override void _Process(double delta)
    {
        try
        {
            _session.Poll();
            if (_session.Revision != _seenRevision)
            {
                _seenRevision = _session.Revision;
                Route();
                (_screen as IScreen)?.Refresh();
            }
            _overlay.Tick();
        }
        catch (Exception e)
        {
            // Sem by se nic dostat nemělo; kdyby ano, klient nespadne a vrátí se na připojení
            _log.Write($"neočekávaná chyba: {e}");
            _session.Abandon();
        }
    }

    public override void _ExitTree()
    {
        // Zavření okna = výpadek klienta (§4.5): ve hře se lze do 60 s vrátit
        _session.Abandon();
        _log.Write("klient ukončen");
        _log.Dispose();
    }

    private void Route()
    {
        var (kind, game) = Target();
        if (kind == _kind && game == _screenGame) return;

        _screen?.QueueFree();
        _kind = kind;
        _screenGame = game;
        _screen = kind switch
        {
            Screen.Connect => new ConnectScreen { Name = "Connect", Session = _session, Args = _args },
            Screen.Lobby => new LobbyScreen { Name = "Lobby", Session = _session },
            _ => new GameScreen { Name = "Game", Session = _session, Model = game! },
        };
        AddChild(_screen);
        MoveChild(_overlay, -1);
    }

    private (Screen, GameModel?) Target()
    {
        if (_session.Link is Link.Disconnected or Link.Connecting) return (Screen.Connect, null);
        if (_session is { MatchResult: not null, FinishedGame: { } finished }) return (Screen.Game, finished);
        if (_session is { Place: Place.Game, Game: { } game }) return (Screen.Game, game);
        return (Screen.Lobby, null);
    }
}

/// <summary>Log klienta do souboru v uživatelském adresáři Godotu (a na konzoli).</summary>
public sealed class ClientLog : IDisposable
{
    private readonly StreamWriter? _file;

    public ClientLog()
    {
        try
        {
            string path = Path.Combine(OS.GetUserDataDir(), "agon-client.log");
            _file = new StreamWriter(path, append: true) { AutoFlush = true };
            GD.Print($"log klienta: {path}");
        }
        catch (Exception e)
        {
            GD.PrintErr($"log nelze otevřít: {e.Message}");
        }
    }

    public void Write(string line)
    {
        string stamped = $"{DateTime.Now:yyyy-MM-dd HH:mm:ss.fff} {line}";
        GD.Print(stamped);
        try
        {
            _file?.WriteLine(stamped);
        }
        catch (Exception)
        {
            // Plný disk apod. nesmí shodit klienta
        }
    }

    public void Dispose() => _file?.Dispose();
}
