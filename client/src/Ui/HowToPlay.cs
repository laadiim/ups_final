using Godot;

namespace Agon.Ui;

/// <summary>
/// Pravidla, která nový hráč potřebuje před prvním tahem, a nic navíc. Barvy v textu jsou
/// barvy, kterými je kreslí plocha.
/// </summary>
public partial class HowToPlay : Control
{
    public event Action? ReturnPressed;

    public override void _Ready()
    {
        SetAnchorsAndOffsetsPreset(LayoutPreset.FullRect);

        var column = Ui.Column(16);
        column.AddChild(Ui.Label("How to play", 32, Ui.Heading));

        var text = new RichTextLabel
        {
            BbcodeEnabled = true,
            FitContent = true,
            AutowrapMode = TextServer.AutowrapMode.WordSmart,
            SizeFlagsHorizontal = SizeFlags.ExpandFill,
            Text = Rules(),
        };
        text.AddThemeFontSizeOverride("normal_font_size", 16);
        text.AddThemeFontSizeOverride("bold_font_size", 16);
        text.AddThemeColorOverride("default_color", Ui.Text);

        var scroll = new ScrollContainer
        {
            CustomMinimumSize = new Vector2(740, 470),
            HorizontalScrollMode = ScrollContainer.ScrollMode.Disabled,
        };
        scroll.AddChild(text);
        column.AddChild(scroll);

        var back = Ui.Button("Back");
        back.Pressed += () => ReturnPressed?.Invoke();
        column.AddChild(back);

        AddChild(Ui.Centred(Ui.Panel(column)));
        back.CallDeferred(Control.MethodName.GrabFocus);
    }

    private static string Rules()
    {
        static string C(Color c, string s) => $"[color=#{c.ToHtml(false)}]{s}[/color]";
        static string H(string s) => $"[font_size=20]{C(Ui.Heading, s)}[/font_size]\n";

        return
            H("Goal")
            + "Get the enemy hero to 0 HP to win a round. The first player to win 3 rounds wins the "
            + "match. You play online against one other player: create a room or join one.\n\n"

            + H("Controls")
            + $"• Click a neighbouring hex to step onto it. {C(HexLayout.ReachHighlight, "Blue")} "
            + "hexes are valid steps.\n"
            + $"• {C(HexLayout.SliceHighlight, "Orange")} hexes are steps that hit the enemy. Hover "
            + "over one to see the damage and where the enemy will be pushed.\n"
            + "• Press the [b]ability[/b] button, then click an outlined hex to use it. Press the "
            + "button again to cancel.\n"
            + "• Press [b]End turn[/b] when you are done.\n\n"

            + H("Your turn")
            + "• You have 3 move points. A step costs 1, or 2 on scree (light gravel). Unused points "
            + "are lost.\n"
            + "• You can use your hero's ability once per turn if it is off cooldown. It costs no "
            + "move points.\n\n"

            + H("Attacking")
            + "• You attack by moving: a step that starts and ends next to the enemy is a "
            + "[b]slice[/b] and deals 1 damage. Only 2 slices per turn deal damage.\n"
            + "• Each point of damage pushes the target 1 hex directly away from you.\n"
            + "• If a boulder, the centre stone, the board edge or the other hero stops the push, the "
            + "target takes +1 damage for each hex left to travel (at most +2). Being pushed into a "
            + "chasm deals 3.\n\n"

            + H("Collapsing edge")
            + "From turn 18, the outer ring of the board collapses every 2 turns, along with anyone "
            + $"standing on it. The next ring to go is outlined in {C(HexLayout.CollapseWarning, "red")}. "
            + "If both heroes are still standing after turn 24, the one with more HP wins the round.\n\n"

            + H("Upgrades")
            + "Both players pick upgrades after each round, and the loser gets more. Start your turn "
            + $"on the {C(HexLayout.Shrine, "gold shrine")} in your opponent's half to get one "
            + "during a round.";
    }
}
