#pragma once

#include "core/DiceRoller.h"
#include "core/Role.h"

#include <QString>

#include <cstddef>

namespace cyred {

struct RollText {
    QString title;      // kind of roll, used as the pop-up title
    QString expression; // everything before " = <total>"
    int total = 0;

    QString text() const; // exact plain-text result line
    QString html() const; // same line, HTML-escaped, total in bold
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

} // namespace RollFormatter

} // namespace cyred
