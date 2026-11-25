#include "core/RollFormatter.h"

#include "core/SkillCatalog.h"
#include "core/Stat.h"

using namespace Qt::StringLiterals;

namespace cyred {

QString RollText::text() const
{
    return expression + u" = "_s + QString::number(total);
}

QString RollText::html() const
{
    return (expression + u" = "_s).toHtmlEscaped() + u"<b>"_s + QString::number(total) + u"</b>"_s;
}

namespace RollFormatter {

QString dice(const D10Roll &roll)
{
    QString s = QString::number(roll.first) + u"(1d10)"_s;
    if (roll.bonus)
        s += u" + "_s + QString::number(*roll.bonus) + u"(1d10)"_s;
    if (roll.malus)
        s += u" - "_s + QString::number(*roll.malus) + u"(1d10)"_s;
    return s;
}

namespace {
RollText skillRoll(const QString &displayName, Stat stat, int statValue, int level, const D10Roll &roll)
{
    RollText r;
    r.title = u"Jet de compétence"_s;
    r.expression = u"Résultat pour la compétence %1 : %2 + %3(%4) + %5(Niveau compétence)"_s
                       .arg(displayName, dice(roll), QString::number(statValue),
                            statCode(stat), QString::number(level));
    r.total = roll.value() + statValue + level;
    return r;
}
} // namespace

RollText skill(std::size_t skillIndex, int statValue, int level, const D10Roll &roll)
{
    const SkillInfo &info = skillInfo(skillIndex);
    return skillRoll(info.nameFr.toString(), info.stat, statValue, level, roll);
}

QString subSkillDisplayName(std::size_t parentIndex, const QString &name)
{
    const QString trimmed = name.trimmed();
    return u"%1 (%2)"_s.arg(skillInfo(parentIndex).nameFr,
                            trimmed.isEmpty() ? u"sans nom"_s : trimmed);
}

RollText subSkill(std::size_t parentIndex, const QString &name, int statValue, int level,
                  const D10Roll &roll)
{
    return skillRoll(subSkillDisplayName(parentIndex, name), skillInfo(parentIndex).stat,
                     statValue, level, roll);
}

RollText roleAbility(RoleId role, int rank, const D10Roll &roll)
{
    const RoleInfo &info = roleInfo(role);
    RollText r;
    r.title = u"Capacité de rôle"_s;
    r.expression = u"Résultat de %1(%2) : %3 + %4(Rang)"_s
                       .arg(info.abilityFr, info.nameFr, dice(roll), QString::number(rank));
    r.total = roll.value() + rank;
    return r;
}

RollText initiative(int ref, const D10Roll &roll)
{
    RollText r;
    r.title = u"Initiative"_s;
    r.expression = u"Initiative : %1 + %2(REF)"_s.arg(dice(roll), QString::number(ref));
    r.total = roll.value() + ref;
    return r;
}

} // namespace RollFormatter

} // namespace cyred
