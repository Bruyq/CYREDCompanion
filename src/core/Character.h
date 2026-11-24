#pragma once

#include "core/Role.h"
#include "core/SkillCatalog.h"
#include "core/Stat.h"

#include <QJsonObject>
#include <QString>
#include <QUuid>

#include <array>
#include <cstddef>

namespace cyred {

class Character
{
public:
    static constexpr int kMinValue = 0;
    static constexpr int kMaxValue = 10;
    static constexpr int kFormatVersion = 1;

    // Creates a character with a fresh UUID and every value at 0.
    explicit Character(QString name = {});

    QUuid id() const { return m_id; }
    void setId(const QUuid &id) { m_id = id; }

    const QString &name() const { return m_name; }
    void setName(const QString &name) { m_name = name; }

    RoleId role() const { return m_role; }
    void setRole(RoleId role) { m_role = role; }
    QStringView roleAbilityName() const { return roleInfo(m_role).abilityFr; }

    int roleRank() const { return m_roleRank; }
    void setRoleRank(int rank) { m_roleRank = clampValue(rank); }

    int stat(Stat s) const { return m_stats[statIndex(s)]; }
    void setStat(Stat s, int value) { m_stats[statIndex(s)] = clampValue(value); }

    int skill(std::size_t index) const { return m_skills.at(index); }
    void setSkill(std::size_t index, int level) { m_skills.at(index) = clampValue(level); }

    QJsonObject toJson() const;
    // Tolerant loader: unknown keys ignored, missing values = 0, out-of-range values clamped.
    static Character fromJson(const QJsonObject &obj);

    static int clampValue(int v);

private:
    QUuid m_id;
    QString m_name;
    RoleId m_role = RoleId::Rockerboy;
    int m_roleRank = 0;
    std::array<int, kStatCount> m_stats{};
    std::array<int, kSkillCount> m_skills{};
};

} // namespace cyred
