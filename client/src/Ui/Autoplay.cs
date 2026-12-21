using Agon.Net;
using Godot;

namespace Agon.Ui;

/// <summary>
/// Vývojový režim <c>--autoplay</c>: klient hraje sám přes stejné metody <see cref="Session"/>,
/// které volá UI, a jen tahy z OPTIONS. Slouží ke zkoušce několika her po sobě a ke snímkům
/// obrazovky; hráč ho normálně nepoužívá.
/// </summary>
public partial class Autoplay : Node
{
    public Session Session { get; init; } = null!;
    public CommandLine Options { get; init; } = null!;

    private readonly Random _rng = new();
    private double _next;
    private int _matches;
    private int _shot;
    private string _lastShotKey = "";
    private double _nextShot;

    public override void _Process(double delta)
    {
        double now = Session.Now;
        Screenshot(now);
        if (now < _next || Session.Link != Link.Online) return;
        _next = now + 0.35;

        if (Session.MatchResult is not null)
        {
            _matches++;
            GD.Print($"autoplay: zápas {_matches} dohrán");
            Session.DismissMatchResult();
            if (_matches >= Options.Matches)
            {
                Session.Quit();
                GetTree().CreateTimer(0.5).Timeout += () => GetTree().Quit();
            }
            _next = now + 1.5;
            return;
        }

        switch (Session.Place)
        {
            case Place.Lobby when Options.Create:
                Session.CreateRoom();
                return;
            case Place.Lobby:
                if (Session.Rooms.FirstOrDefault(r => r.Waiting) is { } room) Session.JoinRoom(room.Id);
                else Session.ListRooms();
                _next = now + 1;
                return;
            case Place.Room:
                return;
        }

        var g = Session.Game!;
        if (g.Offers.FirstOrDefault() is { } offer)
            Session.Take(offer, offer.Choices[_rng.Next(offer.Choices.Count)]);
        else if (g.PickSeat == g.MySeat && g.PickOffered.Count > 0)
            Session.Pick(g.PickOffered[_rng.Next(g.PickOffered.Count)]);
        else if (Session.CanMove && g.Options is { } o)
        {
            if (o.Slices.Count > 0) Session.Step(o.Slices.ElementAt(_rng.Next(o.Slices.Count)));
            else if (o.AbilityUsable && o.AbilityTargets.Count > 0 && _rng.NextDouble() < 0.3)
                Session.Ability(o.AbilityTargets.ElementAt(_rng.Next(o.AbilityTargets.Count)));
            else if (o.Steps.Count > 0 && _rng.NextDouble() < 0.75)
                Session.Step(o.Steps.ElementAt(_rng.Next(o.Steps.Count)));
            else Session.EndTurn();
        }
    }

    /// <summary>Snímek při každé změně obrazovky či fáze a jinak jednou za 3 s.</summary>
    private void Screenshot(double now)
    {
        if (Options.Screenshots is not { } dir) return;
        var g = Session.Game ?? Session.FinishedGame;
        string key = $"{Session.Link}|{Session.Place}|{g?.HasSnapshot}|{g?.Phase}|{g?.Offers.Count}|{Session.MatchResult is null}";
        if (key == _lastShotKey && now < _nextShot) return;
        _lastShotKey = key;
        _nextShot = now + 3;

        // Snímek až po vykreslení aktuálního stavu
        RenderingServer.FramePostDraw += Save;
        void Save()
        {
            RenderingServer.FramePostDraw -= Save;
            try
            {
                Directory.CreateDirectory(dir);
                var image = GetViewport().GetTexture().GetImage();
                image.SavePng(Path.Combine(dir, $"shot_{_shot++:000}.png"));
            }
            catch (Exception e)
            {
                GD.PrintErr($"snímek se nepodařil: {e.Message}");
            }
        }
    }
}
