#pragma once

#include "core/Role.h"
#include "core/SkillCatalog.h"
#include "core/Stat.h"

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QUuid>

#include <array>
#include <cstddef>

namespace cyred {

// A named specialisation of a parent skill (e.g. Langue → Japonais).
struct SubSkill {
    QString name;
    int level = 0;

    bool isEmpty() const { return name.trimmed().isEmpty() && level == 0; }
    friend bool operator==(const SubSkill &, const SubSkill &) = default;
};

class Character
{
public:
    static constexpr int kMinValue = 0;
    static constexpr int kMaxValue = 10;
    static constexpr int kFormatVersion = 2;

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

    // Current value (the one used by every roll).
    int stat(Stat s) const { return m_stats[statIndex(s)]; }
    void setStat(Stat s, int value) { m_stats[statIndex(s)] = clampValue(value); }

    // LUCK and EMP also have an initial value, independent from the current one.
    static constexpr bool hasInitialValue(Stat s) { return s == Stat::LUCK || s == Stat::EMP; }
    // For other stats, returns stat(s).
    int statInitial(Stat s) const;
    // No-op for stats without an initial value.
    void setStatInitial(Stat s, int value);

    // Parent skills (isParentSkill) have no level: skill() returns 0, setSkill() is a no-op.
    int skill(std::size_t index) const { return m_skills.at(index); }
    void setSkill(std::size_t index, int level);

    // Sub-skills of a parent skill, in display order. Every mutator is a no-op
    // when `skillIndex` is not a parent skill or `pos` is out of range.
    const QList<SubSkill> &subSkills(std::size_t skillIndex) const { return m_subSkills.at(skillIndex); }
    // Appends a sub-skill; returns its position, or -1 if `skillIndex` is not a parent skill.
    qsizetype addSubSkill(std::size_t skillIndex, const QString &name = {}, int level = 0);
    void setSubSkillName(std::size_t skillIndex, qsizetype pos, const QString &name);
    void setSubSkillLevel(std::size_t skillIndex, qsizetype pos, int level);
    void removeSubSkill(std::size_t skillIndex, qsizetype pos);

    QJsonObject toJson() const;
    // Tolerant loader: unknown keys ignored, missing values = 0, out-of-range values clamped.
    // Reads format v1 (migrated) and v2.
    static Character fromJson(const QJsonObject &obj);

    static int clampValue(int v);

private:
    bool validSubSkill(std::size_t skillIndex, qsizetype pos) const;

    QUuid m_id;
    QString m_name;
    RoleId m_role = RoleId::Rockerboy;
    int m_roleRank = 0;
    std::array<int, kStatCount> m_stats{};
    std::array<int, kStatCount> m_statsInitial{};
    std::array<int, kSkillCount> m_skills{};
    std::array<QList<SubSkill>, kSkillCount> m_subSkills{};
};

} // namespace cyred
