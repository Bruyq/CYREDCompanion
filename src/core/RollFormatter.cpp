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

RollText skill(std::size_t skillIndex, int statValue, int level, const D10Roll &roll)
{
    const SkillInfo &info = skillInfo(skillIndex);
    RollText r;
    r.title = u"Jet de compétence"_s;
    r.expression = u"Résultat pour la compétence %1 : %2 + %3(%4) + %5(Niveau compétence)"_s
                       .arg(info.nameFr, dice(roll), QString::number(statValue),
                            statCode(info.stat), QString::number(level));
    r.total = roll.value() + statValue + level;
    return r;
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
