#include "Upgrades.hpp"

#include <algorithm>

namespace Game::Rules {

namespace {

constexpr UpgradeDefinition common(UpgradeId id, std::string_view key,
                                   std::string_view name, std::string_view text,
                                   bool stacks, bool live = true) {
  return {id, key, name, text, UpgradePool::Common, stacks, live};
}

constexpr UpgradeDefinition greater(UpgradeId id, std::string_view key,
                                    std::string_view name, std::string_view text,
                                    bool live = true) {
  return {id, key, name, text, UpgradePool::Greater, false, live};
}

constexpr UpgradeDefinition signature(UpgradeId id, std::string_view key,
                                      std::string_view name, std::string_view text,
                                      bool live = false) {
  return {id, key, name, text, UpgradePool::Signature, false, live};
}

using U = UpgradeId;

// Same order as UpgradeId, so an id is also its index
constexpr std::array<UpgradeDefinition, 24> kUpgrades{{
    // §10.4 Common
    common(U::Vigor, "vigor", "Vigor",
           "+3 maximum health, and heal 3 immediately.", true),
    common(U::Might, "might", "Might",
           "+1 slice damage. This also adds a hex of knockback to every slice, "
           "which is not always what you want.",
           true),
    common(U::Fleet, "fleet", "Fleet", "+1 move point per turn.", true),
    common(U::Focus, "focus", "Focus",
           "-1 to your active's cooldown, to a minimum of 2.", true),
    common(U::Aegis, "aegis", "Aegis",
           "-1 to all damage taken, to a minimum of 1 per hit.", true),
    common(U::SureFooted, "sure_footed", "Sure-footed",
           "Scree costs you 1 move point.", false),
    common(U::Ironhide, "ironhide", "Ironhide",
           "You take no slam damage. Falls still hurt.", false),
    common(U::Anchor, "anchor", "Anchor",
           "You are pushed one hex fewer, minimum zero.", true),
    common(U::Momentum, "momentum", "Momentum",
           "Your first slice each turn pushes one hex further. No extra damage.",
           false),
    common(U::HuntersEye, "hunters_eye", "Hunter's Eye",
           "+1 to the range or dash distance of your active.", false),
    // §10.5 Greater
    greater(U::TitansVigor, "titans_vigor", "Titan's Vigor",
            "+6 maximum health, and heal 6 immediately."),
    greater(U::Wrath, "wrath", "Wrath",
            "+1 slice damage and +1 damage on your active ability."),
    greater(U::Windrunner, "windrunner", "Windrunner", "+2 move points per turn."),
    greater(U::SecondWind, "second_wind", "Second Wind",
            "Once per round, the first time you would be reduced to zero "
            "health, you survive on 1 instead and the hero who did it is "
            "pushed 2.",
            false),
    greater(U::Bulwark, "bulwark", "Bulwark",
            "You take no slam damage and are never pushed more than one hex."),
    greater(U::Echo, "echo", "Echo",
            "Once per round, immediately use your active a second time, "
            "ignoring its cooldown.",
            false),
    // §11 Signatures, offered only to their own hero
    signature(U::RageOfPeleusSon, "rage_of_peleus_son", "Rage of Peleus' Son",
              "While in Heel, Achilles' slices deal +1 damage.", true),
    signature(U::TheTwelveLabours, "the_twelve_labours", "The Twelve Labours",
              "The Throw deals 2 and reaches 5 hexes.", true),
    signature(U::TheAvertedEye, "the_averted_eye", "The Averted Eye",
              "The Gaze reaches 4 hexes and deals 1 damage.", true),
    signature(U::TheGreatBow, "the_great_bow", "The Great Bow",
              "The shot deals 3, pushes 3, and reaches 6 hexes.", true),
    signature(U::TheCalydonianHunt, "the_calydonian_hunt", "The Calydonian Hunt",
              "You may have two snares placed at once, and a snare deals 2."),
    signature(U::TheSevenfoldShield, "the_sevenfold_shield",
              "The Sevenfold Shield",
              "Ajax cannot be pushed at all, and any enemy that ends its turn "
              "adjacent to him takes 1."),
    signature(U::LabyrinthLore, "labyrinth_lore", "Labyrinth Lore",
              "The passive also counts hexes adjacent to a chasm, and the "
              "Thread's cooldown drops to 3."),
    signature(U::TheDescent, "the_descent", "The Descent",
              "The Song commands 3 move points, and the enemy may not use an "
              "ability on that turn."),
}};

} // namespace

const std::array<UpgradeDefinition, 24> &upgradeCatalog() { return kUpgrades; }

const UpgradeDefinition &upgradeDefinition(UpgradeId id) {
  return kUpgrades.at(static_cast<std::size_t>(id));
}

std::vector<UpgradeId> upgradePool(UpgradePool pool) {
  std::vector<UpgradeId> result;
  for (const auto &u : kUpgrades)
    if (u.pool == pool)
      result.push_back(u.id);
  return result;
}

std::vector<UpgradeId> availableTo(UpgradePool pool,
                                   const std::vector<UpgradeId> &held) {
  // The C# offered upgrades marked not live too, which then did nothing. They
  // are left out here, like heroes that are not playable are left out of picks.
  std::vector<UpgradeId> result;
  for (const auto &u : kUpgrades) {
    if (u.pool != pool || !u.live)
      continue;
    const bool owned = std::find(held.begin(), held.end(), u.id) != held.end();
    if (u.stacks || !owned)
      result.push_back(u.id);
  }
  return result;
}

std::optional<UpgradeId> findUpgrade(std::string_view key) {
  for (const auto &u : kUpgrades)
    if (u.key == key)
      return u.id;
  return std::nullopt;
}

} // namespace Game::Rules
