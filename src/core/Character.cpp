#include "core/Character.h"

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

QJsonObject Character::toJson() const
{
    QJsonObject stats;
    for (const auto &info : kStats)
        stats.insert(info.code.toString(), stat(info.stat));

    QJsonObject skills;
    for (std::size_t i = 0; i < kSkillCount; ++i)
        if (m_skills[i] != 0)
            skills.insert(kSkills[i].key.toString(), m_skills[i]);

    QJsonObject obj;
    obj.insert(u"version"_s, kFormatVersion);
    obj.insert(u"id"_s, m_id.toString(QUuid::WithoutBraces));
    obj.insert(u"name"_s, m_name);
    obj.insert(u"role"_s, roleInfo(m_role).key.toString());
    obj.insert(u"roleRank"_s, m_roleRank);
    obj.insert(u"stats"_s, stats);
    obj.insert(u"skills"_s, skills);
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
    for (auto it = stats.begin(); it != stats.end(); ++it)
        if (const auto s = statFromCode(it.key()))
            c.setStat(*s, readInt(it.value()));

    const QJsonObject skills = obj.value(u"skills").toObject();
    for (auto it = skills.begin(); it != skills.end(); ++it)
        if (const auto idx = skillIndexFromKey(it.key()))
            c.setSkill(*idx, readInt(it.value()));

    return c;
}

} // namespace cyred
