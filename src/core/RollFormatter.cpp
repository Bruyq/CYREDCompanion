#include "core/RollFormatter.h"

#include "core/SkillCatalog.h"
#include "core/Stat.h"
#include "core/WeaponAttack.h"

using namespace Qt::StringLiterals;

namespace cyred {

QString RollText::text() const
{
    return expression + u" = "_s + QString::number(total);
}

QString RollText::fullText() const
{
    QStringList lines{text()};
    lines += details;
    return lines.join(u'\n');
}

QString RollText::html() const
{
    QString s = (expression + u" = "_s).toHtmlEscaped() + u"<b>"_s + QString::number(total) + u"</b>"_s;
    for (const QString &line : details)
        s += u"<br>"_s + line.toHtmlEscaped();
    return s;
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

namespace {
QString bandList(const QList<WeaponAttack::BandResult> &bands, bool hit, bool withMultiplier)
{
    QStringList parts;
    for (const auto &b : bands) {
        if (b.hit != hit)
            continue;
        if (hit && withMultiplier)
            parts << u"%1 (DV %2, multiplicateur ×%3)"_s.arg(rangeBandLabel(b.band)).arg(b.dv).arg(b.multiplier);
        else
            parts << u"%1 (DV %2)"_s.arg(rangeBandLabel(b.band)).arg(b.dv);
    }
    return parts.isEmpty() ? u"aucune"_s : parts.join(u", "_s);
}

void appendRanges(QStringList &details, const RangeTable &table, int total, int autofireCap)
{
    const auto bands = WeaponAttack::evaluateRanges(table, total, autofireCap);
    details << u"Portées touchées : "_s + bandList(bands, true, autofireCap > 0);
    details << u"Portées manquées : "_s + bandList(bands, false, false);
    if (const auto last = WeaponAttack::lastInRangeMeters(table))
        details << u"Hors de portée au-delà de %1 m."_s.arg(*last);
}

const QString kAimReminder = u"Tir visé : une seule attaque ce tour (tête, objet tenu ou jambe)."_s;
} // namespace

RollText weaponAttack(std::size_t weaponIndex, WeaponMode mode, int statValue, int level,
                      const D10Roll &roll, bool aimed)
{
    const WeaponInfo &info = weaponInfo(weaponIndex);
    if (info.category == WeaponCategory::Melee)
        mode = WeaponMode::Normal;
    aimed = aimed && WeaponAttack::canAim(mode);
    const SkillInfo &skill = skillInfo(WeaponAttack::attackSkillIndex(weaponIndex, mode));

    const QString prefix = mode == WeaponMode::Normal ? u"Attaque"_s : weaponModeName(mode).toString();
    RollText r;
    r.title = u"Attaque"_s;
    r.expression = u"%1 avec %2 : %3 + %4(%5) + %6(%7)"_s
                       .arg(prefix, info.nameFr, dice(roll), QString::number(statValue),
                            statCode(info.stat), QString::number(level), skill.nameFr);
    r.total = roll.value() + statValue + level;
    if (aimed) {
        r.expression += u" - %1(Visée)"_s.arg(WeaponAttack::kAimPenalty);
        r.total -= WeaponAttack::kAimPenalty;
    }

    if (info.category == WeaponCategory::Melee) {
        r.details << u"Le défenseur oppose DEX + Esquive + 1d10 (l'attaque touche si %1 est strictement supérieur)."_s
                         .arg(r.total);
        if (aimed)
            r.details << kAimReminder;
        return r;
    }

    switch (mode) {
    case WeaponMode::Normal:
        appendRanges(r.details, *info.range, r.total, 0);
        if (info.explosive)
            r.details << u"Explosion : zone de 10 m × 10 m autour du point d'impact."_s;
        if (aimed)
            r.details << kAimReminder;
        r.details << u"Un défenseur avec REF 8 ou plus peut esquiver (DEX + Esquive + 1d10) au lieu du DV."_s;
        break;
    case WeaponMode::Autofire:
        appendRanges(r.details, *info.autofireRange, r.total, info.autofireCap);
        break;
    case WeaponMode::Suppressive:
        r.details << u"Chaque cible à pied, à découvert, à %1 m ou moins et en ligne de vue fait %2 + Concentration + 1d10 contre %3."_s
                         .arg(WeaponAttack::kSuppressiveRange)
                         .arg(statCode(Stat::WILL))
                         .arg(r.total);
        r.details << u"En cas d'échec, elle doit utiliser sa prochaine action de mouvement pour se mettre à couvert."_s;
        break;
    case WeaponMode::Shell:
        if (r.total > WeaponAttack::kShellDv)
            r.details << u"Touche (DV %1) : toutes les cibles visibles à 6 m ou moins devant vous subissent %2d6 (un seul jet pour toutes)."_s
                             .arg(WeaponAttack::kShellDv)
                             .arg(WeaponAttack::kShellDamageDice);
        else
            r.details << u"Manqué (DV %1)."_s.arg(WeaponAttack::kShellDv);
        break;
    }
    return r;
}

RollText weaponDamage(std::size_t weaponIndex, WeaponMode mode, const QList<int> &dice)
{
    const WeaponInfo &info = weaponInfo(weaponIndex);
    if (info.category == WeaponCategory::Melee)
        mode = WeaponMode::Normal;

    QString name = info.nameFr.toString();
    if (mode == WeaponMode::Autofire)
        name += u" (tir automatique)"_s;
    else if (mode == WeaponMode::Shell)
        name += u" (cartouche de chevrotine)"_s;

    QStringList values;
    int sum = 0;
    for (const int d : dice) {
        values << QString::number(d);
        sum += d;
    }

    RollText r;
    r.title = u"Dégâts"_s;
    r.expression = u"Dégâts de %1 : %2 (%3d6)"_s.arg(name, values.join(u" + "_s)).arg(dice.size());
    r.total = sum;
    if (mode == WeaponMode::Autofire) {
        QStringList multiples;
        for (int m = 1; m <= info.autofireCap; ++m)
            multiples << u"×%1 = %2"_s.arg(m).arg(m * sum);
        r.details << multiples.join(u", "_s) + u" (utilisez le multiplicateur indiqué par l'attaque)"_s;
    }
    if (WeaponAttack::isCriticalInjury(dice))
        r.details << u"Blessure critique ! +%1 dégâts bonus (appliqués directement aux PV, sans tenir compte de l'armure)."_s
                         .arg(WeaponAttack::kCriticalInjuryBonus);
    if (info.category == WeaponCategory::Melee)
        r.details << u"Les armes de mêlée ignorent la moitié de la protection (SP) de l'armure."_s;
    return r;
}

} // namespace RollFormatter

} // namespace cyred
