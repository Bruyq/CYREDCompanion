#include "core/Character.h"

#include <QJsonArray>
#include <QJsonValue>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace cyred {

namespace {
// Reads an integer from JSON, accepting any numeric value (rounded) and
// treating anything else as 0.
int readInt(const QJsonValue &v)
{
    if (!v.isDouble())
        return 0;
    const double d = v.toDouble();
    if (d >= 1e6)
        return 1'000'000;
    if (d <= -1e6)
        return -1'000'000;
    return static_cast<int>(d >= 0 ? d + 0.5 : d - 0.5);
}
} // namespace

Character::Character(QString name)
    : m_id(QUuid::createUuid())
    , m_name(std::move(name))
{
}

int Character::clampValue(int v)
{
    return std::clamp(v, kMinValue, kMaxValue);
}

int Character::statInitial(Stat s) const
{
    return hasInitialValue(s) ? m_statsInitial[statIndex(s)] : stat(s);
}

void Character::setStatInitial(Stat s, int value)
{
    if (hasInitialValue(s))
        m_statsInitial[statIndex(s)] = clampValue(value);
}

void Character::setSkill(std::size_t index, int level)
{
    if (!isParentSkill(index))
        m_skills.at(index) = clampValue(level);
}

bool Character::validSubSkill(std::size_t skillIndex, qsizetype pos) const
{
    return isParentSkill(skillIndex) && pos >= 0 && pos < m_subSkills[skillIndex].size();
}

qsizetype Character::addSubSkill(std::size_t skillIndex, const QString &name, int level)
{
    if (!isParentSkill(skillIndex))
        return -1;
    m_subSkills[skillIndex].append(SubSkill{name, clampValue(level)});
    return m_subSkills[skillIndex].size() - 1;
}

void Character::setSubSkillName(std::size_t skillIndex, qsizetype pos, const QString &name)
{
    if (validSubSkill(skillIndex, pos))
        m_subSkills[skillIndex][pos].name = name;
}

void Character::setSubSkillLevel(std::size_t skillIndex, qsizetype pos, int level)
{
    if (validSubSkill(skillIndex, pos))
        m_subSkills[skillIndex][pos].level = clampValue(level);
}

void Character::removeSubSkill(std::size_t skillIndex, qsizetype pos)
{
    if (validSubSkill(skillIndex, pos))
        m_subSkills[skillIndex].removeAt(pos);
}

QJsonObject Character::toJson() const
{
    QJsonObject stats;
    for (const auto &info : kStats) {
        if (hasInitialValue(info.stat)) {
            stats.insert(info.code.toString(),
                         QJsonObject{{u"current"_s, stat(info.stat)}, {u"initial"_s, statInitial(info.stat)}});
        } else {
            stats.insert(info.code.toString(), stat(info.stat));
        }
    }

    QJsonObject skills;
    QJsonObject subSkills;
    for (std::size_t i = 0; i < kSkillCount; ++i) {
        if (isParentSkill(i)) {
            QJsonArray list;
            for (const auto &sub : m_subSkills[i])
                list.append(QJsonObject{{u"name"_s, sub.name}, {u"level"_s, sub.level}});
            subSkills.insert(kSkills[i].key.toString(), list);
        } else if (m_skills[i] != 0) {
            skills.insert(kSkills[i].key.toString(), m_skills[i]);
        }
    }

    QJsonObject obj;
    obj.insert(u"version"_s, kFormatVersion);
    obj.insert(u"id"_s, m_id.toString(QUuid::WithoutBraces));
    obj.insert(u"name"_s, m_name);
    obj.insert(u"role"_s, roleInfo(m_role).key.toString());
    obj.insert(u"roleRank"_s, m_roleRank);
    obj.insert(u"stats"_s, stats);
    obj.insert(u"skills"_s, skills);
    obj.insert(u"subSkills"_s, subSkills);
    return obj;
}

Character Character::fromJson(const QJsonObject &obj)
{
    Character c;
    const QUuid id = QUuid::fromString(obj.value(u"id").toString());
    if (!id.isNull())
        c.m_id = id;
    c.m_name = obj.value(u"name").toString();
    if (const auto role = roleFromKey(obj.value(u"role").toString()))
        c.m_role = *role;
    c.setRoleRank(readInt(obj.value(u"roleRank")));

    const QJsonObject stats = obj.value(u"stats").toObject();
    for (auto it = stats.begin(); it != stats.end(); ++it) {
        const auto s = statFromCode(it.key());
        if (!s)
            continue;
        if (it.value().isObject()) {
            const QJsonObject pair = it.value().toObject();
            c.setStat(*s, readInt(pair.value(u"current")));
            c.setStatInitial(*s, readInt(pair.value(u"initial")));
        } else {
            // v1: a single value is both the current and the initial value.
            c.setStat(*s, readInt(it.value()));
            c.setStatInitial(*s, readInt(it.value()));
        }
    }

    const QJsonObject skills = obj.value(u"skills").toObject();
    for (auto it = skills.begin(); it != skills.end(); ++it) {
        const auto idx = skillIndexFromKey(it.key());
        if (!idx)
            continue;
        if (isParentSkill(*idx)) {
            // v1: the old level of a parent skill becomes an unnamed sub-skill.
            const int level = clampValue(readInt(it.value()));
            if (level > 0)
                c.addSubSkill(*idx, QString(), level);
        } else {
            c.setSkill(*idx, readInt(it.value()));
        }
    }

    const QJsonObject subSkills = obj.value(u"subSkills").toObject();
    for (auto it = subSkills.begin(); it != subSkills.end(); ++it) {
        const auto idx = skillIndexFromKey(it.key());
        if (!idx || !isParentSkill(*idx))
            continue;
        const QJsonArray list = it.value().toArray();
        for (const QJsonValue &entry : list) {
            const QJsonObject sub = entry.toObject();
            c.addSubSkill(*idx, sub.value(u"name").toString(), readInt(sub.value(u"level")));
        }
    }

    return c;
}

} // namespace cyred
