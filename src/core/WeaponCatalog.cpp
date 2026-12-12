#include "core/WeaponCatalog.h"

#include "core/SkillCatalog.h"

using namespace Qt::StringLiterals;

namespace cyred {

namespace {
constexpr bool sameText(QStringView a, QStringView b)
{
    if (a.size() != b.size())
        return false;
    for (qsizetype i = 0; i < a.size(); ++i)
        if (a[i] != b[i])
            return false;
    return true;
}
} // namespace

static_assert([] {
    for (std::size_t i = 0; i < kWeapons.size(); ++i)
        for (std::size_t j = i + 1; j < kWeapons.size(); ++j)
            if (sameText(kWeapons[i].nameFr, kWeapons[j].nameFr) || sameText(kWeapons[i].key, kWeapons[j].key))
                return false;
    return true;
}(), "weapon names and keys must be unique");

static_assert([] {
    for (const auto &weapon : kWeapons) {
        bool found = false;
        for (const auto &skill : kSkills)
            found = found || sameText(skill.key, weapon.skillKey);
        if (!found)
            return false;
    }
    return true;
}(), "every weapon skill key must exist in kSkills");

static_assert([] {
    for (const auto &weapon : kWeapons) {
        const bool ranged = weapon.category == WeaponCategory::Ranged;
        if (ranged != (weapon.range != nullptr))
            return false;
        if ((weapon.autofireCap > 0) != (weapon.autofireRange != nullptr))
            return false;
    }
    return true;
}(), "ranged weapons need a range table, autofire weapons an autofire table");

const WeaponInfo &weaponInfo(std::size_t index)
{
    return kWeapons.at(index);
}

std::optional<std::size_t> weaponIndexFromKey(QStringView key)
{
    for (std::size_t i = 0; i < kWeapons.size(); ++i)
        if (kWeapons[i].key == key)
            return i;
    return std::nullopt;
}

std::size_t weaponSkillIndex(std::size_t weaponIndex)
{
    // Checked at compile time: the key always exists.
    return skillIndexFromKey(weaponInfo(weaponIndex).skillKey).value_or(0);
}

QList<WeaponMode> availableModes(std::size_t weaponIndex)
{
    const WeaponInfo &info = weaponInfo(weaponIndex);
    QList<WeaponMode> modes{WeaponMode::Normal};
    if (info.autofireCap > 0)
        modes << WeaponMode::Autofire << WeaponMode::Suppressive;
    if (info.shell)
        modes << WeaponMode::Shell;
    return modes;
}

QStringView weaponModeName(WeaponMode mode)
{
    switch (mode) {
    case WeaponMode::Normal:      return u"Normal";
    case WeaponMode::Autofire:    return u"Tir automatique";
    case WeaponMode::Suppressive: return u"Tir de suppression";
    case WeaponMode::Shell:       return u"Cartouche de chevrotine";
    }
    return {};
}

QString rangeBandLabel(std::size_t band)
{
    const RangeBand &b = kRangeBands.at(band);
    return u"%1–%2 m"_s.arg(b.min).arg(b.max);
}

} // namespace cyred
