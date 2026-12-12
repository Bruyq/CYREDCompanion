#include "core/WeaponAttack.h"

#include "core/SkillCatalog.h"

#include <algorithm>

namespace cyred::WeaponAttack {

int ammoCost(WeaponMode mode)
{
    return mode == WeaponMode::Autofire || mode == WeaponMode::Suppressive ? kAutofireAmmoCost : 1;
}

bool canAim(WeaponMode mode)
{
    return mode == WeaponMode::Normal;
}

bool dealsDamage(WeaponMode mode)
{
    return mode != WeaponMode::Suppressive;
}

bool hasEnoughAmmo(const WeaponInfo &info, int ammo, WeaponMode mode)
{
    return info.magazine <= 0 || ammo >= ammoCost(mode);
}

std::size_t attackSkillIndex(std::size_t weaponIndex, WeaponMode mode)
{
    if (mode == WeaponMode::Autofire || mode == WeaponMode::Suppressive)
        return skillIndexFromKey(u"autofire").value_or(0);
    return weaponSkillIndex(weaponIndex);
}

int damageDiceCount(const WeaponInfo &info, WeaponMode mode)
{
    switch (mode) {
    case WeaponMode::Autofire: return kAutofireDamageDice;
    case WeaponMode::Shell:    return kShellDamageDice;
    case WeaponMode::Normal:
    case WeaponMode::Suppressive:
        break;
    }
    return info.damageDice;
}

QList<BandResult> evaluateRanges(const RangeTable &table, int total, int autofireCap)
{
    QList<BandResult> results;
    for (std::size_t band = 0; band < kRangeBandCount; ++band) {
        const int dv = table.dv[band];
        if (dv == kOutOfRange)
            continue;
        BandResult r{band, dv, total > dv};
        if (r.hit && autofireCap > 0)
            r.multiplier = std::min(total - dv, autofireCap);
        results.append(r);
    }
    return results;
}

std::optional<int> lastInRangeMeters(const RangeTable &table)
{
    if (std::ranges::none_of(table.dv, [](int dv) { return dv == kOutOfRange; }))
        return std::nullopt;
    std::optional<int> last;
    for (std::size_t band = 0; band < kRangeBandCount; ++band)
        if (table.dv[band] != kOutOfRange)
            last = kRangeBands[band].max;
    return last;
}

bool isCriticalInjury(const QList<int> &dice)
{
    return std::ranges::count(dice, 6) >= 2;
}

} // namespace cyred::WeaponAttack
