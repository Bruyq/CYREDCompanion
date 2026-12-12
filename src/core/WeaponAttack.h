#pragma once

#include "core/WeaponCatalog.h"

#include <QList>

#include <cstddef>
#include <optional>

namespace cyred {

// Weapon rules as pure functions (no state, no widgets).
namespace WeaponAttack {

inline constexpr int kAimPenalty = 8;
inline constexpr int kAutofireAmmoCost = 10;
inline constexpr int kShellDv = 13;
inline constexpr int kShellDamageDice = 3;
inline constexpr int kAutofireDamageDice = 2;
inline constexpr int kCriticalInjuryBonus = 5;
inline constexpr int kSuppressiveRange = 25; // metres

// Ammunition spent by one attack in `mode` (1, or 10 for autofire / suppressive fire).
int ammoCost(WeaponMode mode);
// Only the Normal mode can aim.
bool canAim(WeaponMode mode);
// Suppressive fire deals no damage.
bool dealsDamage(WeaponMode mode);
// Weapons without a magazine (melee, bow) never run out.
bool hasEnoughAmmo(const WeaponInfo &info, int ammo, WeaponMode mode);
// Skill rolled for an attack: Autofire for autofire / suppressive fire, otherwise the weapon's skill.
std::size_t attackSkillIndex(std::size_t weaponIndex, WeaponMode mode);
// Number of d6 rolled by the "Dégâts" button.
int damageDiceCount(const WeaponInfo &info, WeaponMode mode);

struct BandResult {
    std::size_t band;   // index in kRangeBands
    int dv;
    bool hit;           // total strictly greater than dv
    int multiplier = 0; // autofire only: min(total - dv, cap) for a hit band
};

// Every band of `table` that is in range, in increasing distance.
// `autofireCap` > 0 computes the autofire multiplier of the hit bands.
QList<BandResult> evaluateRanges(const RangeTable &table, int total, int autofireCap = 0);
// Upper bound (metres) of the last band in range, if the table has out-of-range bands.
std::optional<int> lastInRangeMeters(const RangeTable &table);
// At least two dice show a 6.
bool isCriticalInjury(const QList<int> &dice);

} // namespace WeaponAttack

} // namespace cyred
