using Godot;

namespace Agon.Ui;

/// <summary>
/// Volby z příkazové řádky (za <c>--</c>, např. <c>Agon.x86_64 -- --host 10.0.0.5 --nick pepa --connect</c>):
///
///   --host &lt;adresa&gt;, --port &lt;n&gt;, --nick &lt;přezdívka&gt;   předvyplní obrazovku připojení
///   --connect                                    rovnou se připojí
///   --autoplay                                   vývojový režim: klient hraje sám náhodnými platnými tahy
///   --create                                     s --autoplay zakládá místnost (jinak vstupuje do čekající)
///   --matches &lt;n&gt;                               s --autoplay skončí po n zápasech
///   --screenshots &lt;adresář&gt;                      ukládá snímky obrazovky (pro kontrolu UI)
/// </summary>
public sealed class CommandLine
{
    public string? Host { get; private set; }
    public string? Port { get; private set; }
    public string? Nick { get; private set; }
    public bool Connect { get; private set; }
    public bool Autoplay { get; private set; }
    public bool Create { get; private set; }
    public int Matches { get; private set; } = 1;
    public string? Screenshots { get; private set; }

    public static CommandLine Parse()
    {
        var c = new CommandLine();
        var args = OS.GetCmdlineUserArgs();
        for (int i = 0; i < args.Length; i++)
        {
            string? Value() => i + 1 < args.Length ? args[++i] : null;
            switch (args[i])
            {
                case "--host": c.Host = Value(); break;
                case "--port": c.Port = Value(); break;
                case "--nick": c.Nick = Value(); break;
                case "--connect": c.Connect = true; break;
                case "--autoplay": c.Autoplay = true; c.Connect = true; break;
                case "--create": c.Create = true; break;
                case "--matches": c.Matches = int.TryParse(Value(), out int n) && n > 0 ? n : 1; break;
                case "--screenshots": c.Screenshots = Value(); break;
                default: GD.PrintErr($"neznámá volba {args[i]}"); break;
            }
        }
        return c;
    }
}
