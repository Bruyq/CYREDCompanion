#pragma once

#include "core/Stat.h"

#include <QList>
#include <QString>
#include <QStringView>

#include <array>
#include <cstddef>
#include <optional>

namespace cyred {

enum class WeaponCategory { Melee, Ranged };

// Firing modes. Normal exists for every weapon; the others are alternative modes.
enum class WeaponMode { Normal, Autofire, Suppressive, Shell };

// Range bands of the core book, in metres, in increasing distance.
struct RangeBand {
    int min;
    int max;
};

inline constexpr std::size_t kRangeBandCount = 8;
inline constexpr std::array<RangeBand, kRangeBandCount> kRangeBands{{
    {0, 6}, {7, 12}, {13, 25}, {26, 50}, {51, 100}, {101, 200}, {201, 400}, {401, 800},
}};

// DV of a band that cannot be hit at all.
inline constexpr int kOutOfRange = -1;

struct RangeTable {
    QStringView nameFr;
    std::array<int, kRangeBandCount> dv; // kOutOfRange when the band cannot be hit
};

namespace range {
inline constexpr int X = kOutOfRange;
inline constexpr RangeTable kPistol         {u"Pistolet",              {13, 15, 20, 25, 30, 30, X,  X}};
inline constexpr RangeTable kSmg            {u"PM",                    {15, 13, 15, 20, 25, 25, 30, X}};
inline constexpr RangeTable kShotgunSlug    {u"Fusil à pompe (balle)", {13, 15, 20, 25, 30, 35, X,  X}};
inline constexpr RangeTable kAssaultRifle   {u"Fusil d'assaut",        {17, 16, 15, 13, 15, 20, 25, 30}};
inline constexpr RangeTable kSniperRifle    {u"Fusil de précision",    {30, 25, 25, 20, 15, 16, 17, 20}};
inline constexpr RangeTable kBow            {u"Arc",                   {15, 13, 15, 17, 20, 22, X,  X}};
inline constexpr RangeTable kGrenadeLauncher{u"Lance-grenades",        {16, 15, 15, 17, 20, 22, 25, X}};
inline constexpr RangeTable kRocketLauncher {u"Lance-roquettes",       {17, 16, 15, 15, 20, 20, 25, 30}};
// Autofire tables: nothing beyond 100 m.
inline constexpr RangeTable kSmgAutofire          {u"PM (tir automatique)",             {20, 17, 20, 25, 30, X, X, X}};
inline constexpr RangeTable kAssaultRifleAutofire {u"Fusil d'assaut (tir automatique)", {22, 20, 17, 20, 25, X, X, X}};
} // namespace range

struct WeaponInfo {
    QStringView key;      // stable JSON identifier
    QStringView nameFr;   // display name (the weapon type)
    WeaponCategory category;
    QStringView skillKey; // skill used by the Normal mode (key in kSkills)
    Stat stat;            // DEX for melee, REF for ranged
    int hands;
    int damageDice;       // number of d6 in Normal mode
    int rof;              // attacks per round
    bool concealable;
    int magazine;         // 0: no magazine (melee weapons, bow)
    int autofireCap;      // > 0: has Autofire and Suppressive fire modes, with this multiplier cap
    bool shell;           // has the Shotgun shell mode
    bool explosive;       // 10 m × 10 m blast
    const RangeTable *range;         // Normal mode (null for melee)
    const RangeTable *autofireRange; // Autofire mode (null if none)
};

using WC = WeaponCategory;

// Display order of the add list: melee first, then ranged.
inline constexpr std::array<WeaponInfo, 23> kWeapons{{
    // key                          name                           cat         skill             stat       H  dmg ROF conceal mag cap shell  expl   range                    autofire range
    {u"light_melee_cut",            u"Couteau de combat",          WC::Melee,  u"melee_weapon",  Stat::DEX, 1,  1,  2,  true,   0,  0, false, false, nullptr,                 nullptr},
    {u"light_melee_tomahawk",       u"Tomahawk",                   WC::Melee,  u"melee_weapon",  Stat::DEX, 1,  1,  2,  true,   0,  0, false, false, nullptr,                 nullptr},
    {u"medium_melee_rod1",          u"Batte de baseball",          WC::Melee,  u"melee_weapon",  Stat::DEX, 1,  2,  2,  false,  0,  0, false, false, nullptr,                 nullptr},
    {u"medium_melee_rod2",          u"Pied de biche",              WC::Melee,  u"melee_weapon",  Stat::DEX, 1,  2,  2,  false,  0,  0, false, false, nullptr,                 nullptr},
    {u"medium_melee_machette",      u"Machette",                   WC::Melee,  u"melee_weapon",  Stat::DEX, 1,  2,  2,  false,  0,  0, false, false, nullptr,                 nullptr},
    {u"heavy_melee_rod3",           u"Tuyeau en plomb",            WC::Melee,  u"melee_weapon",  Stat::DEX, 2,  3,  2,  false,  0,  0, false, false, nullptr,                 nullptr},
    {u"heavy_melee_sword",          u"Épée",                       WC::Melee,  u"melee_weapon",  Stat::DEX, 2,  3,  2,  false,  0,  0, false, false, nullptr,                 nullptr},
    {u"heavy_melee_rod4",           u"Batte cloutée",              WC::Melee,  u"melee_weapon",  Stat::DEX, 2,  3,  2,  false,  0,  0, false, false, nullptr,                 nullptr},
    {u"very_heavy_melee_chainsaw",  u"Tronçonneuse",               WC::Melee,  u"melee_weapon",  Stat::DEX, 2,  4,  1,  false,  0,  0, false, false, nullptr,                 nullptr},
    {u"very_heavy_melee_pickaxe",   u"Pioche",                     WC::Melee,  u"melee_weapon",  Stat::DEX, 2,  4,  1,  false,  0,  0, false, false, nullptr,                 nullptr},
    {u"very_heavy_melee_turbine",   u"Pale d'hélicoptère",         WC::Melee,  u"melee_weapon",  Stat::DEX, 2,  4,  1,  false,  0,  0, false, false, nullptr,                 nullptr},
    {u"very_heavy_melee_naginata",  u"Naginata",                   WC::Melee,  u"melee_weapon",  Stat::DEX, 2,  4,  1,  false,  0,  0, false, false, nullptr,                 nullptr},
    {u"medium_pistol",              u"Pistolet moyen",             WC::Ranged, u"handgun",       Stat::REF, 1,  2,  2,  true,   12, 0, false, false, &range::kPistol,         nullptr},
    {u"heavy_pistol",               u"Pistolet lourd",             WC::Ranged, u"handgun",       Stat::REF, 1,  3,  2,  true,   8,  0, false, false, &range::kPistol,         nullptr},
    {u"very_heavy_pistol",          u"Pistolet très lourd",        WC::Ranged, u"handgun",       Stat::REF, 1,  4,  1,  false,  8,  0, false, false, &range::kPistol,         nullptr},
    {u"smg",                        u"Pistolet-mitrailleur",       WC::Ranged, u"handgun",       Stat::REF, 1,  2,  1,  true,   30, 3, false, false, &range::kSmg,            &range::kSmgAutofire},
    {u"heavy_smg",                  u"Pistolet-mitrailleur lourd", WC::Ranged, u"handgun",       Stat::REF, 1,  3,  1,  false,  40, 3, false, false, &range::kSmg,            &range::kSmgAutofire},
    {u"shotgun",                    u"Fusil à pompe",              WC::Ranged, u"shoulder_arms", Stat::REF, 2,  5,  1,  false,  4,  0, true,  false, &range::kShotgunSlug,    nullptr},
    {u"assault_rifle",              u"Fusil d'assaut",             WC::Ranged, u"shoulder_arms", Stat::REF, 2,  5,  1,  false,  25, 4, false, false, &range::kAssaultRifle,   &range::kAssaultRifleAutofire},
    {u"sniper_rifle",               u"Fusil de précision",         WC::Ranged, u"shoulder_arms", Stat::REF, 2,  5,  1,  false,  4,  0, false, false, &range::kSniperRifle,    nullptr},
    {u"bow",                        u"Arc / Arbalète",             WC::Ranged, u"archery",       Stat::REF, 2,  4,  1,  false,  0,  0, false, false, &range::kBow,            nullptr},
    {u"grenade_launcher",           u"Lance-grenades",             WC::Ranged, u"heavy_weapons", Stat::REF, 2,  6,  1,  false,  2,  0, false, true,  &range::kGrenadeLauncher, nullptr},
    {u"rocket_launcher",            u"Lance-roquettes",            WC::Ranged, u"heavy_weapons", Stat::REF, 2,  8,  1,  false,  1,  0, false, true,  &range::kRocketLauncher, nullptr},
}};

inline constexpr std::size_t kWeaponCount = kWeapons.size();

const WeaponInfo &weaponInfo(std::size_t index);
std::optional<std::size_t> weaponIndexFromKey(QStringView key);
// Index in kSkills of the skill used by the weapon's Normal mode.
std::size_t weaponSkillIndex(std::size_t weaponIndex);
// Normal first, then the alternative modes of the weapon.
QList<WeaponMode> availableModes(std::size_t weaponIndex);
QStringView weaponModeName(WeaponMode mode);
// "13–25 m"
QString rangeBandLabel(std::size_t band);

} // namespace cyred
