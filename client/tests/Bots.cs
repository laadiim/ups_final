using Agon.Net;

namespace Agon.Tests;

/// <summary>
/// Dva klienti s <see cref="Session"/> (stejný kód jako v Godot klientovi) odehrají proti
/// skutečnému serveru několik zápasů po sobě. Hrají náhodně, ale jen tahy z OPTIONS.
/// Ověřuje, že klient přijme vše, co server posílá, a že server nedostane žádný chybný požadavek.
/// </summary>
internal static class Bots
{
    private sealed class Bot(string nick, int seed)
    {
        public readonly string Nick = nick;
        public readonly Session Session = new() { Log = _ => { } };
        public readonly Random Rng = new(seed);
        public int Matches;
        public int ActionsThisTurn;
        public int LastTurn = -1;
        public double NextList;
        public readonly List<string> Problems = [];
    }

    public static int Run(string host, int port, int matches)
    {
        var alice = new Bot("botalice", 1);
        var bob = new Bot("botbob", 2);
        Bot[] bots = [alice, bob];
        foreach (var b in bots) b.Session.Connect(host, port, b.Nick);

        var deadline = DateTime.UtcNow.AddSeconds(120 * matches);
        while (DateTime.UtcNow < deadline && bots.Any(b => b.Matches < matches))
        {
            foreach (var b in bots)
            {
                b.Session.Poll();
                while (b.Session.Notices.TryDequeue(out var n))
                    if (n.StartsWith("The server rejected")) b.Problems.Add(n);
                b.Session.GameLog.Clear();
                if (b.Session.Link == Link.Disconnected)
                {
                    Console.WriteLine($"{b.Nick}: odpojen: {b.Session.DisconnectReason}");
                    return 1;
                }
                Step(b, b == alice, matches);
            }
            Thread.Sleep(1);
        }

        foreach (var b in bots)
        {
            Console.WriteLine($"{b.Nick}: zápasů {b.Matches}, problémy: {(b.Problems.Count == 0 ? "žádné" : string.Join("; ", b.Problems))}");
            b.Session.Quit();
            b.Session.Poll();
        }
        bool ok = bots.All(b => b.Matches >= matches && b.Problems.Count == 0);
        Console.WriteLine(ok ? "RESULT: PASS" : "RESULT: FAIL");
        return ok ? 0 : 1;
    }

    private static void Step(Bot b, bool creator, int matches)
    {
        var s = b.Session;
        if (s.Link != Link.Online) return;

        if (s.MatchResult is { } result)
        {
            b.Matches++;
            Console.WriteLine($"{b.Nick}: zápas {b.Matches} skončil, vyhrál hráč {result.Winner} ({result.Wins0}:{result.Wins1}, {result.Reason})");
            s.DismissMatchResult();
            return;
        }
        if (s.Place == Place.Lobby && b.Matches >= matches) return;

        switch (s.Place)
        {
            case Place.Lobby when creator:
                s.CreateRoom();
                return;
            case Place.Lobby:
            {
                var room = s.Rooms.FirstOrDefault(r => r.Waiting && r.Creator == "botalice");
                if (room is not null) s.JoinRoom(room.Id);
                else if (s.Now > b.NextList)
                {
                    b.NextList = s.Now + 0.1;
                    s.ListRooms();
                }
                return;
            }
            case Place.Room:
                return;
        }

        var g = s.Game!;
        if (g.Offers.FirstOrDefault() is { } offer)
        {
            s.Take(offer, offer.Choices[b.Rng.Next(offer.Choices.Count)]);
            return;
        }
        if (g.PickSeat == g.MySeat && g.PickOffered.Count > 0)
        {
            s.Pick(g.PickOffered[b.Rng.Next(g.PickOffered.Count)]);
            return;
        }
        if (!s.CanMove) return;

        if (g.Turn != b.LastTurn)
        {
            b.LastTurn = g.Turn;
            b.ActionsThisTurn = 0;
        }
        var o = g.Options!;
        if (++b.ActionsThisTurn > 8) s.EndTurn();
        else if (o.Slices.Count > 0) s.Step(o.Slices.ElementAt(b.Rng.Next(o.Slices.Count)));
        else if (o.AbilityUsable && o.AbilityTargets.Count > 0 && b.Rng.NextDouble() < 0.3)
            s.Ability(o.AbilityTargets.ElementAt(b.Rng.Next(o.AbilityTargets.Count)));
        else if (o.Phases.Count > 0 && b.Rng.NextDouble() < 0.2)
            s.PhaseThrough(o.Phases.ElementAt(b.Rng.Next(o.Phases.Count)));
        else if (o.Steps.Count > 0 && b.Rng.NextDouble() < 0.8)
            s.Step(o.Steps.ElementAt(b.Rng.Next(o.Steps.Count)));
        else s.EndTurn();
    }
}
