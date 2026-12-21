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
        column.AddChild(Ui.Label("Jak hrát", 32, Ui.Heading));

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

        var back = Ui.Button("Zpět");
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
            H("Cíl")
            + "Srazte zdraví nepřátelského hrdiny na 0 a vyhrajete kolo. Zápas vyhrává, kdo první "
            + "vyhraje 3 kola. Hraje se po síti proti druhému hráči: přihlaste se na server, "
            + "založte místnost nebo vstupte do cizí.\n\n"

            + H("Ovládání")
            + $"• Klikněte na sousední pole a hrdina na něj vkročí. {C(HexLayout.ReachHighlight, "Modrá")} "
            + "pole jsou platné kroky.\n"
            + $"• {C(HexLayout.SliceHighlight, "Oranžová")} pole jsou kroky, které zasáhnou. Po najetí "
            + "myší ukážou poškození a kam bude nepřítel odhozen.\n"
            + "• Tlačítko [b]schopnosti[/b] zapne výběr cíle, pak klikněte na orámované pole. "
            + "Dalším stiskem výběr zrušíte.\n"
            + "• Tlačítkem [b]Konec tahu[/b] předáte tah soupeři.\n\n"

            + H("Váš tah")
            + "• Máte 3 body pohybu. Krok stojí 1, suť (světlý štěrk) 2. Nevyužité body propadnou.\n"
            + "• Jednou za tah smíte použít schopnost hrdiny, pokud není ve stavu přebíjení. "
            + "Nestojí body pohybu.\n\n"

            + H("Útok")
            + "• Pohyb je útok: krok, který začíná i končí vedle nepřítele, je [b]seknutí[/b] "
            + "za 1 poškození. Poškození dávají jen 2 seknutí za tah.\n"
            + "• Každý bod poškození odhodí cíl o 1 pole přímo od vás.\n"
            + "• Zastaví-li odhoz balvan, Omfalos, okraj plochy nebo druhý hrdina, cíl utrží +1 "
            + "za každé pole, které neurazil (nejvýš +2). Odhoz do propasti způsobí 3.\n\n"

            + H("Břeh")
            + "Od 18. tahu se každé 2 tahy zřítí okrajový prstenec ostrova i s tím, kdo na něm "
            + $"stojí. Prstenec, který padne příště, je orámován {C(HexLayout.CollapseWarning, "červeně")}. "
            + "Stojí-li po 24. tahu oba hrdinové, kolo vyhrává ten s víc zdravím.\n\n"

            + H("Vylepšení")
            + "Po každém kole si oba hráči vyberou vylepšení, poražený víc. Začněte tah na "
            + $"{C(HexLayout.Shrine, "zlaté svatyni")} v soupeřově polovině a získáte jedno uprostřed kola.";
    }
}
