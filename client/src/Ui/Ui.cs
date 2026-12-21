using Godot;

namespace Agon.Ui;

/// <summary>
/// Společné stavební prvky obrazovek, aby připojení, lobby, výběr hrdinů i výsledek vypadaly
/// jako jedno rozhraní. Text leží na moři, proto používá světlý konec palety.
/// </summary>
public static class Ui
{
    public static readonly Color Text = HexLayout.Tint;
    public static readonly Color Quiet = HexLayout.Line;
    public static readonly Color Heading = HexLayout.Glow;
    public static readonly Color Warning = new("e8836f");
    public static readonly Color PanelFill = new("2b3440");

    /// <summary>Barva hráče zesvětlená tak, aby byla čitelná na moři.</summary>
    public static Color PlayerText(int seat) => HexLayout.PlayerColour(seat).Lightened(0.35f);

    public static Label Label(string text, int size, Color colour,
        HorizontalAlignment align = HorizontalAlignment.Center, bool wrap = false)
    {
        var label = new Label
        {
            Text = text,
            HorizontalAlignment = align,
            AutowrapMode = wrap ? TextServer.AutowrapMode.WordSmart : TextServer.AutowrapMode.Off,
        };
        label.AddThemeFontSizeOverride("font_size", size);
        label.AddThemeColorOverride("font_color", colour);
        return label;
    }

    public static Button Button(string text, float width = 260f)
    {
        var button = new Button
        {
            Text = text,
            CustomMinimumSize = new Vector2(width, 46),
            SizeFlagsHorizontal = Control.SizeFlags.ShrinkCenter,
        };
        button.AddThemeFontSizeOverride("font_size", 18);
        return button;
    }

    public static LineEdit Input(string text, string placeholder, int maxLength, float width = 320f)
    {
        var edit = new LineEdit
        {
            Text = text,
            PlaceholderText = placeholder,
            MaxLength = maxLength,
            CustomMinimumSize = new Vector2(width, 40),
        };
        edit.AddThemeFontSizeOverride("font_size", 18);
        return edit;
    }

    public static StyleBoxFlat Box(Color fill, Color border, int borderWidth = 1)
    {
        var box = new StyleBoxFlat { BgColor = fill, BorderColor = border };
        box.SetBorderWidthAll(borderWidth);
        box.SetCornerRadiusAll(6);
        box.SetContentMarginAll(22);
        return box;
    }

    /// <summary>Panel s okrajem kolem sloupce prvků.</summary>
    public static PanelContainer Panel(Control content, Color? border = null, int borderWidth = 1)
    {
        var panel = new PanelContainer();
        panel.AddThemeStyleboxOverride("panel", Box(PanelFill, border ?? Quiet with { A = 0.35f }, borderWidth));
        panel.AddChild(content);
        return panel;
    }

    public static VBoxContainer Column(int separation = 12)
    {
        var column = new VBoxContainer();
        column.AddThemeConstantOverride("separation", separation);
        return column;
    }

    public static HBoxContainer Row(int separation = 12)
    {
        var row = new HBoxContainer { Alignment = BoxContainer.AlignmentMode.Center };
        row.AddThemeConstantOverride("separation", separation);
        return row;
    }

    /// <summary>Kontejner přes celou obrazovku, který vycentruje obsah.</summary>
    public static CenterContainer Centred(Control content)
    {
        var centre = new CenterContainer();
        centre.SetAnchorsAndOffsetsPreset(Control.LayoutPreset.FullRect);
        centre.AddChild(content);
        return centre;
    }

    public static Control Gap(float height) => new() { CustomMinimumSize = new Vector2(0, height) };
}
