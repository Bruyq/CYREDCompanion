#pragma once

#include "core/DiceRoller.h"
#include "core/Role.h"
#include "core/WeaponCatalog.h"

#include <QList>
#include <QString>
#include <QStringList>

#include <cstddef>

namespace cyred {

struct RollText {
    QString title;      // kind of roll, used as the pop-up title
    QString expression; // everything before " = <total>"
    int total = 0;
    QStringList details; // extra lines shown under the result line

    QString text() const;     // exact plain-text result line
    QString fullText() const; // result line then the details, one per line
    QString html() const;     // same, HTML-escaped, total in bold, lines separated by <br>
};

// Single source of all roll result strings.
namespace RollFormatter {

QString dice(const D10Roll &roll); // "6(1d10)", "10(1d10) + 3(1d10)", "1(1d10) - 5(1d10)"

RollText skill(std::size_t skillIndex, int statValue, int level, const D10Roll &roll);
// "Langue (Japonais)", or "Langue (sans nom)" when the name is blank.
QString subSkillDisplayName(std::size_t parentIndex, const QString &name);
// Same as skill(), the stat being the parent's; `statValue` is that stat's current value.
RollText subSkill(std::size_t parentIndex, const QString &name, int statValue, int level,
                  const D10Roll &roll);
RollText roleAbility(RoleId role, int rank, const D10Roll &roll);
RollText initiative(int ref, const D10Roll &roll);

// Weapon attack: 1d10 + stat + skill level [- 8 if aimed]. `statValue` and `level`
// are those of the attack (DEX / melee weapon for melee; REF and
// WeaponAttack::attackSkillIndex() for ranged). `aimed` is ignored for modes that cannot aim.
RollText weaponAttack(std::size_t weaponIndex, WeaponMode mode, int statValue, int level,
                      const D10Roll &roll, bool aimed);
// "4 + 6 + 2 (3d6)" with the multiplier table in autofire and the critical injury line.
RollText weaponDamage(std::size_t weaponIndex, WeaponMode mode, const QList<int> &dice);

} // namespace RollFormatter

} // namespace cyred
