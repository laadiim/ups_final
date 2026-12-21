namespace Agon.Net;

public sealed record HeroInfo(
    string Id,
    string Name,
    string Epithet,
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
        new HeroInfo("achilles", "Achilles", "rychlonohý", "rváč · hazardér",
            "Ichór a pata",
            "Na začátku každého jeho tahu se parita přepne. V lichých tazích je v Patě a veškeré "
            + "poškození, které utrží, je dvojnásobné; v sudých je v Ichóru a neutrží nic. "
            + "Odhoz to neovlivní.",
            "myrmidon_charge", "Myrmidonský útok",
            "Vyrazí až o 4 pole v přímce, bez bodů pohybu. První nepřítel v cestě utrží 2 "
            + "poškození a je odhozen o 2; Achilles zastaví na poli před ním. Cesta musí být "
            + "průchozí."),
        new HeroInfo("heracles", "Héraklés", "v lví kůži", "rváč · kontrola",
            "Nemejská kůže",
            "Každé příchozí poškození je o 1 menší, nejméně však 1 za zásah.",
            "herculean_throw", "Héraklův hod",
            "Popadne sousedního nepřítele, způsobí mu 1 poškození a mrští jím až o 3 pole "
            + "libovolným směrem. Platí pravidla nárazu i propasti."),
        new HeroInfo("perseus", "Perseus", "s okřídlenými sandály", "šermíř · kontrola",
            "Okřídlené sandály",
            "Suť stojí Persea jen 1 bod pohybu a jednou za tah smí projít balvanem, aniž by "
            + "na něm zastavil.",
            "gorgons_gaze", "Pohled Gorgony",
            "Nepřítel do vzdálenosti 3 na dohled má v příštím tahu nula bodů pohybu; "
            + "schopnost použít smí. Bez poškození a bez odhozu."),
        new HeroInfo("odysseus", "Odysseus", "mnohoúskočný", "střelec · vyčerpání",
            "Mētis",
            "Nestojí-li na začátku tahu vedle nepřítele, získá +1 bod pohybu.",
            "bow_of_ithaca", "Luk z Ithaky",
            "Výstřel po přímce až na 4 pole. První zasažený nepřítel utrží 2 poškození a je "
            + "odhozen o 2. Vyžaduje přímou viditelnost."),
        new HeroInfo("atalanta", "Atalanta", "rychlonohá", "šermířka · zóny",
            "Rychlé nohy", "+1 bod pohybu za tah. Třetí seknutí to nepřidá.",
            "hunters_snare", "Lovcova past",
            "Položí past na volné pole do vzdálenosti 2. První nepřítel, který na ni vstoupí, "
            + "utrží 1 poškození a přijde o všechny body pohybu."),
        new HeroInfo("ajax", "Aiás", "hradba", "tank · rváč",
            "Věžový štít", "Aiás není nikdy odhozen o víc než jedno pole a neutrží poškození nárazem.",
            "shield_bash", "Úder štítem",
            "Sousední nepřítel utrží 1 poškození a je odhozen o 2. Platí pravidla nárazu i propasti."),
        new HeroInfo("theseus", "Théseus", "přemožitel Mínótaura", "znalec terénu",
            "Přemožitel Mínótaura",
            "Jednou za tah způsobí seknutí nepříteli u balvanu, Omfalu nebo okraje plochy "
            + "+1 poškození, a tedy i +1 pole odhozu.",
            "ariadnes_thread", "Ariadnina nit",
            "Přenese se na pole, kde stál na začátku svého předchozího tahu, je-li volné a průchozí."),
        new HeroInfo("orpheus", "Orfeus", "s lyrou", "kontrola · oslabení",
            "Ozvěna lyry",
            "Nepřítel, který skončí tah vedle Orfea, má v příštím tahu o bod pohybu méně.",
            "song_of_charming", "Okouzlující píseň",
            "Určí pole do vzdálenosti 3 od nepřítele. V příštím tahu musí nepřítel první 2 body "
            + "pohybu utratit cestou k tomuto poli."),
    }.ToDictionary(h => h.Id);

    public static readonly IReadOnlyDictionary<string, UpgradeInfo> Upgrades = new[]
    {
        new UpgradeInfo("vigor", "Síla života", "+3 k maximálnímu zdraví a okamžitě vyléčí 3.", "common"),
        new UpgradeInfo("might", "Moc", "+1 poškození seknutím, a tím i +1 pole odhozu.", "common"),
        new UpgradeInfo("fleet", "Hbitost", "+1 bod pohybu za tah.", "common"),
        new UpgradeInfo("focus", "Soustředění", "-1 k přebíjení schopnosti, nejméně na 2.", "common"),
        new UpgradeInfo("aegis", "Egida", "-1 ke každému poškození, nejméně 1 za zásah.", "common"),
        new UpgradeInfo("sure_footed", "Jistý krok", "Suť stojí jen 1 bod pohybu.", "common"),
        new UpgradeInfo("ironhide", "Železná kůže", "Žádné poškození nárazem. Pád do propasti bolí dál.", "common"),
        new UpgradeInfo("anchor", "Kotva", "Odhoz o jedno pole menší, nejméně nula.", "common"),
        new UpgradeInfo("momentum", "Rozmach", "První seknutí v tahu odhodí o pole dál, bez poškození navíc.", "common"),
        new UpgradeInfo("hunters_eye", "Lovcovo oko", "+1 k dosahu nebo délce výpadu schopnosti.", "common"),
        new UpgradeInfo("titans_vigor", "Titánská síla", "+6 k maximálnímu zdraví a okamžitě vyléčí 6.", "greater"),
        new UpgradeInfo("wrath", "Hněv", "+1 poškození seknutím i schopností.", "greater"),
        new UpgradeInfo("windrunner", "Běžec větru", "+2 body pohybu za tah.", "greater"),
        new UpgradeInfo("second_wind", "Druhý dech",
            "Jednou za kolo přežije úder, který by ho srazil na nulu, s 1 zdravím a útočník je odhozen o 2.", "greater"),
        new UpgradeInfo("bulwark", "Násep", "Žádné poškození nárazem a odhoz nejvýš o jedno pole.", "greater"),
        new UpgradeInfo("echo", "Ozvěna", "Jednou za kolo použije schopnost podruhé, bez přebíjení.", "greater"),
        new UpgradeInfo("rage_of_peleus_son", "Hněv Péleovce", "V Patě dávají Achillova seknutí +1 poškození.", "signature"),
        new UpgradeInfo("the_twelve_labours", "Dvanáct prací", "Hod způsobí 2 poškození a dolétne až na 5 polí.", "signature"),
        new UpgradeInfo("the_averted_eye", "Odvrácený zrak", "Pohled dosáhne na 4 pole a způsobí 1 poškození.", "signature"),
        new UpgradeInfo("the_great_bow", "Velký luk", "Výstřel způsobí 3, odhodí o 3 a doletí na 6 polí.", "signature"),
        new UpgradeInfo("the_calydonian_hunt", "Kalydónský hon", "Dvě pasti najednou a past způsobí 2.", "signature"),
        new UpgradeInfo("the_sevenfold_shield", "Sedmerý štít",
            "Aiáse nelze odhodit a nepřítel, který skončí tah vedle něj, utrží 1.", "signature"),
        new UpgradeInfo("labyrinth_lore", "Znalost labyrintu",
            "Pasivní schopnost počítá i pole u propasti a nit se přebíjí jen 3 tahy.", "signature"),
        new UpgradeInfo("the_descent", "Sestup",
            "Píseň ovládne 3 body pohybu a nepřítel v tom tahu nesmí použít schopnost.", "signature"),
    }.ToDictionary(u => u.Id);

    public static HeroInfo Hero(string id) => Heroes[id];
    public static UpgradeInfo Upgrade(string id) => Upgrades[id];
    public static string HeroName(string? id) => id is not null && Heroes.TryGetValue(id, out var h) ? h.Name : "?";
    public static string UpgradeName(string id) => Upgrades.TryGetValue(id, out var u) ? u.Name : id;

    public static string AbilityName(string abilityId) =>
        Heroes.Values.FirstOrDefault(h => h.AbilityId == abilityId)?.AbilityName ?? abilityId;
}
