#include "Heroes.hpp"

namespace Game::Rules {

namespace {

// The design rule for the roster: every hero changes how the slice works for them
constexpr std::array<HeroDefinition, 8> kHeroes{{
    {
        .id = HeroId::Achilles,
        .key = "achilles",
        .name = "Achilles",
        .epithet = "of the swift feet",
        .archetype = "Bruiser - gambler",
        .passive = HeroPassive::IchorAndHeel,
        .passiveName = "Ichor and Heel",
        .passiveText =
            "Parity flips at the start of each of his turns. Through odd turns he "
            "is in Heel and all damage he takes is doubled; through even turns he "
            "is in Ichor and all damage he takes is zero. Knockback is unaffected "
            "by either state.",
        .abilityId = "myrmidon_charge",
        .abilityName = "Myrmidon Charge",
        .abilityText =
            "Dash up to 4 hexes in a straight line, free of move points. The first "
            "enemy in the path takes 2 damage and is pushed 2; Achilles stops in "
            "the hex before them. The path must be clear of impassable hexes.",
        .abilityCooldown = 3,
        .abilityRange = 4,
        .abilityDamage = 2,
        .abilityPush = 2,
        .signature = UpgradeId::RageOfPeleusSon,
        .passiveLive = true,
        .abilityLive = true,
    },
    {
        .id = HeroId::Heracles,
        .key = "heracles",
        .name = "Heracles",
        .epithet = "of the lion's hide",
        .archetype = "Bruiser - control",
        .passive = HeroPassive::NemeanHide,
        .passiveName = "Nemean Hide",
        .passiveText = "Reduce all incoming damage by 1, to a minimum of 1 per hit.",
        .abilityId = "herculean_throw",
        .abilityName = "Herculean Throw",
        .abilityText =
            "Grab an adjacent enemy, deal 1 damage, and hurl them up to 3 hexes in "
            "any direction you choose. Slam and chasm rules apply.",
        .abilityCooldown = 4,
        .abilityRange = 1,
        .abilityDamage = 1,
        .abilityPush = 3,
        .signature = UpgradeId::TheTwelveLabours,
        .passiveLive = true,
        .abilityLive = true,
    },
    {
        .id = HeroId::Perseus,
        .key = "perseus",
        .name = "Perseus",
        .epithet = "of the winged sandals",
        .archetype = "Skirmisher - control",
        .passive = HeroPassive::WingedSandals,
        .passiveName = "Winged Sandals",
        .passiveText =
            "Scree costs Perseus 1 move point, and once per turn he may move "
            "through a boulder hex without stopping on it.",
        .abilityId = "gorgons_gaze",
        .abilityName = "Gorgon's Gaze",
        .abilityText =
            "Target an enemy within 3 in line of sight. On their next turn they "
            "have zero move points; they may still use an ability. No damage, no "
            "push.",
        .abilityCooldown = 4,
        .abilityRange = 3,
        .abilityDamage = 0,
        .abilityPush = 0,
        .signature = UpgradeId::TheAvertedEye,
        .passiveLive = true,
        .abilityLive = true,
    },
    {
        .id = HeroId::Odysseus,
        .key = "odysseus",
        .name = "Odysseus",
        .epithet = "of many turnings",
        .archetype = "Ranged - attrition",
        .passive = HeroPassive::Metis,
        .passiveName = "Metis",
        .passiveText =
            "At the start of your turn, if you are not adjacent to the enemy, gain "
            "+1 move point.",
        .abilityId = "bow_of_ithaca",
        .abilityName = "The Bow of Ithaca",
        .abilityText =
            "Fire along a straight line up to 4 hexes. The first enemy struck takes "
            "2 damage and is pushed 2. Requires line of sight.",
        .abilityCooldown = 3,
        .abilityRange = 4,
        .abilityDamage = 2,
        .abilityPush = 2,
        .signature = UpgradeId::TheGreatBow,
        .passiveLive = true,
        .abilityLive = true,
    },
    {
        .id = HeroId::Atalanta,
        .key = "atalanta",
        .name = "Atalanta",
        .epithet = "swift of foot",
        .archetype = "Skirmisher - zoner",
        .passive = HeroPassive::SwiftOfFoot,
        .passiveName = "Swift of Foot",
        .passiveText =
            "+1 move point per turn. This does not buy a third slice - the slice "
            "cap still applies - it buys the freedom to choose every engagement.",
        .abilityId = "hunters_snare",
        .abilityName = "Hunter's Snare",
        .abilityText =
            "Place a snare on an empty hex within 2. The first enemy to enter it "
            "takes 1 damage and their move points immediately drop to zero. One "
            "snare at a time.",
        .abilityCooldown = 3,
        .abilityRange = 2,
        .abilityDamage = 1,
        .abilityPush = 0,
        .signature = UpgradeId::TheCalydonianHunt,
        .passiveLive = true,
        .abilityLive = false,
    },
    {
        .id = HeroId::Ajax,
        .key = "ajax",
        .name = "Ajax",
        .epithet = "the bulwark",
        .archetype = "Tank - brawler",
        .passive = HeroPassive::TowerShield,
        .passiveName = "Tower Shield",
        .passiveText = "Ajax is never pushed more than one hex and takes no slam damage.",
        .abilityId = "shield_bash",
        .abilityName = "Shield Bash",
        .abilityText =
            "An adjacent enemy takes 1 damage and is pushed 2. Slam and chasm "
            "rules apply.",
        .abilityCooldown = 3,
        .abilityRange = 1,
        .abilityDamage = 1,
        .abilityPush = 2,
        .signature = UpgradeId::TheSevenfoldShield,
        .passiveLive = true,
        .abilityLive = false,
    },
    {
        .id = HeroId::Theseus,
        .key = "theseus",
        .name = "Theseus",
        .epithet = "the minotaur's bane",
        .archetype = "Terrain specialist",
        .passive = HeroPassive::MinotaurSlayer,
        .passiveName = "Minotaur Slayer",
        .passiveText =
            "Once per turn, a slice against an enemy adjacent to a boulder, the "
            "Omphalos, or the board edge deals +1 damage - and therefore +1 hex of "
            "knockback.",
        .abilityId = "ariadnes_thread",
        .abilityName = "Ariadne's Thread",
        .abilityText =
            "Teleport to the hex you occupied at the start of your previous turn, "
            "if it is empty and passable.",
        .abilityCooldown = 4,
        .abilityRange = 0,
        .abilityDamage = 0,
        .abilityPush = 0,
        .signature = UpgradeId::LabyrinthLore,
        .passiveLive = false,
        .abilityLive = false,
    },
    {
        .id = HeroId::Orpheus,
        .key = "orpheus",
        .name = "Orpheus",
        .epithet = "of the lyre",
        .archetype = "Control - debuff",
        .passive = HeroPassive::LyresEcho,
        .passiveName = "Lyre's Echo",
        .passiveText =
            "An enemy that ends its turn adjacent to Orpheus has one fewer move "
            "point on its next turn.",
        .abilityId = "song_of_charming",
        .abilityName = "Song of Charming",
        .abilityText =
            "Name a hex within 3 of the enemy. On their next turn their first 2 "
            "move points must be spent moving toward that hex by the shortest "
            "legal route.",
        .abilityCooldown = 4,
        .abilityRange = 3,
        .abilityDamage = 0,
        .abilityPush = 0,
        .signature = UpgradeId::TheDescent,
        .passiveLive = false,
        .abilityLive = false,
    },
}};

} // namespace

const std::array<HeroDefinition, 8> &heroCatalog() { return kHeroes; }

const HeroDefinition &heroDefinition(HeroId id) {
  return kHeroes.at(static_cast<std::size_t>(id));
}

std::vector<HeroId> playableHeroes() {
  std::vector<HeroId> result;
  for (const auto &h : kHeroes)
    if (h.playable())
      result.push_back(h.id);
  return result;
}

std::optional<HeroId> findHero(std::string_view key) {
  for (const auto &h : kHeroes)
    if (h.key == key)
      return h.id;
  return std::nullopt;
}

} // namespace Game::Rules
