namespace Agon.Net;

public sealed record HeroInfo(
    string Id,
    string Name,
    string Archetype,
    string PassiveName,
    string PassiveText,
    string AbilityId,
    string AbilityName,
    string AbilityText);

public sealed record UpgradeInfo(string Id, string Name, string Text, string Pool);

/// <summary>
/// Jména a texty hrdinů a vylepšení podle identifikátorů z protokolu (§2), a několik
/// konstant pravidel, které klient potřebuje jen pro zobrazení (odpočet zřícení okraje).
///
/// Protokol jména ani texty nepřenáší. Patří do sdílených dat (<c>shared/data</c>), jejichž
/// formát zatím není rozhodnutý; do té doby je má klient zde. Žádná pravidla se tu nepočítají.
/// </summary>
public static class Catalog
{
    public const int ProtocolVersion = 1;

    /// <summary>
    /// Otisk sdílených dat (§13). Server ho zatím nepočítá a čeká samé nuly
    /// (TODO v server/src/main.cpp); až budou soubory v shared/data, spočítá ho i klient.
    /// </summary>
    public const string DataHash = "0000000000000000";

    public const int DefaultPort = 4242;

    // Výchozí pravidla (agon-client RulesConfig): okraj padá od 18. tahu každé 2 tahy,
    // celkem třikrát, a 24. tahem kolo končí.
    public const int CollapseStart = 18;
    public const int CollapseEvery = 2;
    public const int CollapseCount = 3;
    public const int DeadlineTurn = CollapseStart + CollapseEvery * CollapseCount;

    /// <summary>
    /// Za kolik tahů se zřítí okraj (0 = na konci tohoto tahu, null = už nepadá). Stejný
    /// vzorec jako na serveru; klient jím jen posouvá odpočet ze SNAPSHOT mezi snímky.
    /// </summary>
    public static int? TurnsUntilCollapse(int turn, int survivingRadius)
    {
        if (survivingRadius <= 1) return null;
        int next = turn < CollapseStart
            ? CollapseStart
            : turn + (CollapseEvery - (turn - CollapseStart) % CollapseEvery) % CollapseEvery;
        return Math.Max(0, next - turn);
    }

    public static readonly IReadOnlyDictionary<string, HeroInfo> Heroes = new[]
    {
        new HeroInfo("achilles", "Achilles", "Brawler · high risk",
            "Ichor and Heel",
            "Alternates every turn. On odd turns he is in Heel and takes double damage; on even "
            + "turns he is in Ichor and takes none. Knockback works as usual in both.",
            "myrmidon_charge", "Myrmidon Charge",
            "Dash up to 4 hexes in a straight line without spending move points. The first enemy "
            + "in the way takes 2 damage and is pushed 2 hexes; Achilles stops in front of them. "
            + "The path must be passable."),
        new HeroInfo("heracles", "Heracles", "Brawler · control",
            "Nemean Hide",
            "Takes 1 less damage from every hit, but always at least 1.",
            "herculean_throw", "Herculean Throw",
            "Deal 1 damage to an adjacent enemy and throw them up to 3 hexes in any direction. "
            + "Slams and chasms apply."),
        new HeroInfo("perseus", "Perseus", "Skirmisher · control",
            "Winged Sandals",
            "Scree costs 1 move point instead of 2. Once per turn he can move through a boulder, "
            + "but not stop on it.",
            "gorgons_gaze", "Gorgon's Gaze",
            "An enemy within 3 hexes and in line of sight gets no move points next turn. They can "
            + "still use their ability. No damage or knockback."),
        new HeroInfo("odysseus", "Odysseus", "Ranged · attrition",
            "Metis",
            "Gets +1 move point if no enemy is adjacent at the start of his turn.",
            "bow_of_ithaca", "Bow of Ithaca",
            "Shoot up to 4 hexes in a straight line. The first enemy hit takes 2 damage and is "
            + "pushed 2 hexes. Needs line of sight."),
        new HeroInfo("atalanta", "Atalanta", "Skirmisher · zoning",
            "Swift of Foot", "+1 move point per turn. The limit of 2 slices still applies.",
            "hunters_snare", "Hunter's Snare",
            "Place a snare on an empty hex within 2 hexes. The first enemy to step on it takes 1 "
            + "damage and loses all remaining move points."),
        new HeroInfo("ajax", "Ajax", "Tank · brawler",
            "Tower Shield", "Never pushed more than 1 hex and takes no slam damage.",
            "shield_bash", "Shield Bash",
            "An adjacent enemy takes 1 damage and is pushed 2 hexes. Slams and chasms apply."),
        new HeroInfo("theseus", "Theseus", "Terrain specialist",
            "Minotaur Slayer",
            "Once per turn, a slice against an enemy next to a boulder, the centre stone or the "
            + "board edge deals +1 damage, which also pushes them 1 hex further.",
            "ariadnes_thread", "Ariadne's Thread",
            "Teleport to the hex where he started his previous turn, if it is empty and passable."),
        new HeroInfo("orpheus", "Orpheus", "Control · debuff",
            "Echo of the Lyre",
            "An enemy that ends its turn next to Orpheus has 1 less move point next turn.",
            "song_of_charming", "Song of Charming",
            "Choose a hex within 3 hexes of the enemy. Next turn they must spend their first 2 "
            + "move points moving toward it."),
    }.ToDictionary(h => h.Id);

    public static readonly IReadOnlyDictionary<string, UpgradeInfo> Upgrades = new[]
    {
        new UpgradeInfo("vigor", "Vigor", "+3 max HP and heal 3 now.", "common"),
        new UpgradeInfo("might", "Might", "+1 slice damage, which also pushes 1 hex further.", "common"),
        new UpgradeInfo("fleet", "Fleet", "+1 move point per turn.", "common"),
        new UpgradeInfo("focus", "Focus", "-1 ability cooldown, down to 2 at the lowest.", "common"),
        new UpgradeInfo("aegis", "Aegis", "Take 1 less damage from every hit, but at least 1.", "common"),
        new UpgradeInfo("sure_footed", "Sure-footed", "Scree costs 1 move point instead of 2.", "common"),
        new UpgradeInfo("ironhide", "Ironhide", "No slam damage. Chasms still hurt.", "common"),
        new UpgradeInfo("anchor", "Anchor", "You are pushed 1 hex less.", "common"),
        new UpgradeInfo("momentum", "Momentum", "Your first slice each turn pushes 1 hex further. No extra damage.", "common"),
        new UpgradeInfo("hunters_eye", "Hunter's Eye", "+1 ability range or dash distance.", "common"),
        new UpgradeInfo("titans_vigor", "Titan's Vigor", "+6 max HP and heal 6 now.", "greater"),
        new UpgradeInfo("wrath", "Wrath", "+1 damage on slices and your ability.", "greater"),
        new UpgradeInfo("windrunner", "Windrunner", "+2 move points per turn.", "greater"),
        new UpgradeInfo("second_wind", "Second Wind",
            "Once per round, survive a hit that would kill you with 1 HP and push the attacker 2 hexes.", "greater"),
        new UpgradeInfo("bulwark", "Bulwark", "No slam damage, and you are never pushed more than 1 hex.", "greater"),
        new UpgradeInfo("echo", "Echo", "Once per round, use your ability a second time, ignoring its cooldown.", "greater"),
        new UpgradeInfo("rage_of_peleus_son", "Rage of Peleus' Son", "Slices deal +1 damage while in Heel.", "signature"),
        new UpgradeInfo("the_twelve_labours", "The Twelve Labours", "Herculean Throw deals 2 damage and reaches 5 hexes.", "signature"),
        new UpgradeInfo("the_averted_eye", "The Averted Eye", "Gorgon's Gaze reaches 4 hexes and deals 1 damage.", "signature"),
        new UpgradeInfo("the_great_bow", "The Great Bow", "Bow of Ithaca deals 3 damage, pushes 3 hexes and reaches 6.", "signature"),
        new UpgradeInfo("the_calydonian_hunt", "The Calydonian Hunt", "You can have 2 snares out at once, and they deal 2 damage.", "signature"),
        new UpgradeInfo("the_sevenfold_shield", "The Sevenfold Shield",
            "Ajax can't be pushed, and an enemy that ends its turn next to him takes 1 damage.", "signature"),
        new UpgradeInfo("labyrinth_lore", "Labyrinth Lore",
            "Minotaur Slayer also counts hexes next to a chasm, and Ariadne's Thread has a cooldown of 3.", "signature"),
        new UpgradeInfo("the_descent", "The Descent",
            "Song of Charming controls 3 move points, and the enemy can't use their ability that turn.", "signature"),
    }.ToDictionary(u => u.Id);

    public static HeroInfo Hero(string id) => Heroes[id];
    public static UpgradeInfo Upgrade(string id) => Upgrades[id];
    public static string HeroName(string? id) => id is not null && Heroes.TryGetValue(id, out var h) ? h.Name : "?";
    public static string UpgradeName(string id) => Upgrades.TryGetValue(id, out var u) ? u.Name : id;

    public static string AbilityName(string abilityId) =>
        Heroes.Values.FirstOrDefault(h => h.AbilityId == abilityId)?.AbilityName ?? abilityId;
}
