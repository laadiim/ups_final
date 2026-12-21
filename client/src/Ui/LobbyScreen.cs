using Agon.Net;
using Godot;

namespace Agon.Ui;

/// <summary>
/// Lobby: seznam místností, založení a vstup do místnosti (§6). Když hráč založil místnost
/// a čeká na soupeře, ukazuje to samé místo čekání a tlačítko pro odchod.
/// Seznam se obnovuje při vstupu do lobby a tlačítkem; sám se neobnovuje, protože když se
/// nic neděje, má po síti chodit jen PING.
/// </summary>
public partial class LobbyScreen : Control, IScreen
{
    public Session Session { get; init; } = null!;

    private Label _who = null!;
    private ItemList _rooms = null!;
    private Label _empty = null!;
    private Button _join = null!;
    private Button _create = null!;
    private Button _refresh = null!;
    private Control _lobby = null!;
    private Control _waiting = null!;
    private Label _waitingText = null!;
    private readonly List<RoomInfo> _shown = [];

    public override void _Ready()
    {
        SetAnchorsAndOffsetsPreset(LayoutPreset.FullRect);

        var column = Ui.Column(12);
        column.CustomMinimumSize = new Vector2(560, 0);
        column.AddChild(Ui.Label("Lobby", 36, Ui.Heading));
        _who = Ui.Label("", 16, Ui.Quiet);
        column.AddChild(_who);

        // ---- Seznam místností ----
        var lobby = Ui.Column(10);
        _rooms = new ItemList { CustomMinimumSize = new Vector2(540, 300), SelectMode = ItemList.SelectModeEnum.Single };
        _rooms.AddThemeFontSizeOverride("font_size", 18);
        _rooms.ItemSelected += _ => SyncButtons();
        _rooms.ItemActivated += _ => OnJoin();
        lobby.AddChild(_rooms);
        _empty = Ui.Label("Žádné místnosti. Založte novou a počkejte na soupeře.", 15, Ui.Quiet);
        lobby.AddChild(_empty);

        var buttons = Ui.Row(10);
        _join = Ui.Button("Vstoupit", 170);
        _join.Pressed += OnJoin;
        _create = Ui.Button("Založit místnost", 200);
        _create.Pressed += () => Session.CreateRoom();
        _refresh = Ui.Button("Obnovit", 150);
        _refresh.Pressed += () => Session.ListRooms();
        buttons.AddChild(_join);
        buttons.AddChild(_create);
        buttons.AddChild(_refresh);
        lobby.AddChild(buttons);
        _lobby = lobby;
        column.AddChild(lobby);

        // ---- Čekání na soupeře ----
        var waiting = Ui.Column(14);
        _waitingText = Ui.Label("", 22, Ui.Text);
        waiting.AddChild(Ui.Gap(40));
        waiting.AddChild(_waitingText);
        waiting.AddChild(Ui.Label("Hra začne, jakmile se připojí druhý hráč.", 16, Ui.Quiet));
        waiting.AddChild(Ui.Gap(20));
        var leave = Ui.Button("Opustit místnost");
        leave.Pressed += () => Session.Leave();
        waiting.AddChild(leave);
        _waiting = waiting;
        column.AddChild(waiting);

        column.AddChild(Ui.Gap(16));
        var logout = Ui.Button("Odhlásit se");
        logout.Pressed += () => Session.Quit();
        column.AddChild(logout);

        AddChild(Ui.Centred(Ui.Panel(column)));
        Refresh();
    }

    public void Refresh()
    {
        bool waiting = Session.Place == Place.Room;
        _lobby.Visible = !waiting;
        _waiting.Visible = waiting;
        _who.Text = $"Přihlášen jako {Session.Nick} na {Session.Host}:{Session.Port}";
        _waitingText.Text = $"Místnost {Session.RoomId}: čekáte na soupeře…";

        // Seznam se přestaví jen při změně, ať se neztrácí výběr
        if (!_shown.SequenceEqual(Session.Rooms))
        {
            int? selected = SelectedRoom()?.Id;
            _rooms.Clear();
            _shown.Clear();
            foreach (var room in Session.Rooms)
            {
                string state = room.Waiting ? "čeká na soupeře" : "hraje se";
                int index = _rooms.AddItem($"Místnost {room.Id}   ·   {room.Creator}   ·   {state} ({room.Players}/2)");
                _rooms.SetItemDisabled(index, !room.Waiting);
                _shown.Add(room);
                if (room.Id == selected) _rooms.Select(index);
            }
        }
        _empty.Visible = Session.Rooms.Count == 0;
        SyncButtons();
    }

    private RoomInfo? SelectedRoom()
    {
        var selected = _rooms.GetSelectedItems();
        return selected.Length == 1 && selected[0] < _shown.Count ? _shown[selected[0]] : null;
    }

    private void SyncButtons()
    {
        bool online = Session.Online;
        _join.Disabled = !online || SelectedRoom() is not { Waiting: true };
        _create.Disabled = !online;
        _refresh.Disabled = !online;
    }

    private void OnJoin()
    {
        if (SelectedRoom() is { Waiting: true } room) Session.JoinRoom(room.Id);
    }
}
