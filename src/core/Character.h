#pragma once

#include "core/CyberwareCatalog.h"
#include "core/Role.h"
#include "core/SkillCatalog.h"
#include "core/Stat.h"
#include "core/WeaponCatalog.h"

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

// A weapon owned by the character. Every statistic comes from the catalogue entry `typeId`.
struct WeaponInstance {
    QString typeId; // key in kWeapons
    int ammo = 0;   // current ammunition, in [0, magazine]; 0 without magazine

    friend bool operator==(const WeaponInstance &, const WeaponInstance &) = default;
};

// A free-form inventory item.
struct InventoryItem {
    QString title;
    QString description;

    friend bool operator==(const InventoryItem &, const InventoryItem &) = default;
};

// An implant installed in a slot of a cyberware section.
struct Implant {
    QString name;
    int humanityLoss = 0; // in [0, Character::kMaxHumanityLoss]
    QString description;

    friend bool operator==(const Implant &, const Implant &) = default;
};

// A piece of the character's background: a title, unique within the character, and a text.
struct Story {
    QString title;
    QString description;

    friend bool operator==(const Story &, const Story &) = default;
};

class Character
{
public:
    static constexpr int kMinValue = 0;
    static constexpr int kMaxValue = 10;
    static constexpr int kFormatVersion = 5;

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

    // Weapons, in the order they were added. Every mutator is a no-op when `pos` is out of range.
    const QList<WeaponInstance> &weapons() const { return m_weapons; }
    // Appends a weapon with a full magazine; returns its position, or -1 for an unknown type.
    qsizetype addWeapon(QStringView typeId);
    void removeWeapon(qsizetype pos);
    // Clamped to [0, magazine].
    void setWeaponAmmo(qsizetype pos, int ammo);
    void reloadWeapon(qsizetype pos);
    // Spends `count` rounds; returns false (and spends nothing) if there are not enough.
    // Weapons without a magazine always succeed and spend nothing.
    bool consumeAmmo(qsizetype pos, int count);
    // Index in kWeapons of the weapon at `pos` (the type is always known).
    std::size_t weaponIndex(qsizetype pos) const;

    // Inventory items, in the order they were added.
    const QList<InventoryItem> &inventory() const { return m_inventory; }
    // Appends an item; returns its position.
    qsizetype addItem(const QString &title, const QString &description = {});
    // No-op when `pos` is out of range.
    void removeItem(qsizetype pos);

    // Money, in eddies, clamped to [0, kMaxMoney].
    static constexpr int kMaxMoney = 999'999'999;
    int eddies() const { return m_eddies; }
    void setEddies(int amount) { m_eddies = clampMoney(amount); }
    // Rent to pay each month.
    int rent() const { return m_rent; }
    void setRent(int amount) { m_rent = clampMoney(amount); }
    static int clampMoney(int v);

    // Cyberware, one section per kCyberSections entry. Implants only exist in an
    // active section (base piece installed), up to the section's slot count.
    static constexpr int kMaxHumanityLoss = 100;
    bool cyberSectionActive(std::size_t section) const { return m_cyberActive.at(section); }
    // Activating always succeeds. Deactivating a section that still holds
    // implants is refused (returns false).
    bool setCyberSectionActive(std::size_t section, bool active);
    const QList<Implant> &implants(std::size_t section) const { return m_implants.at(section); }
    // Appends an implant (humanity loss clamped); returns its position, or -1 if
    // the section is inactive or full.
    qsizetype addImplant(std::size_t section, const QString &name, int humanityLoss,
                         const QString &description = {});
    // No-op when `pos` is out of range.
    void removeImplant(std::size_t section, qsizetype pos);
    // Sum of the humanity loss of every implant.
    int totalHumanityLoss() const;

    // Stories, in the order they were added. Titles are stored trimmed and
    // descriptions without trailing whitespace; neither is ever empty, and two
    // titles never match (trimmed, case-insensitive).
    const QList<Story> &stories() const { return m_stories; }
    // True if another story than the one at `exceptPos` already uses `title`.
    bool hasStoryTitle(const QString &title, qsizetype exceptPos = -1) const;
    // Appends a story; returns its position, or -1 if the title or the
    // description is empty or the title is already used.
    qsizetype addStory(const QString &title, const QString &description);
    // Return false (and change nothing) when `pos` is out of range, the value is
    // empty or, for the title, already used by another story.
    bool setStoryTitle(qsizetype pos, const QString &title);
    bool setStoryDescription(qsizetype pos, const QString &description);
    // No-op when `pos` is out of range.
    void removeStory(qsizetype pos);

    QJsonObject toJson() const;
    // Tolerant loader: unknown keys ignored, missing values = 0, out-of-range values clamped.
    // Reads format v1, v2, v3, v4 (migrated) and v5.
    static Character fromJson(const QJsonObject &obj);

    static int clampValue(int v);

private:
    bool validSubSkill(std::size_t skillIndex, qsizetype pos) const;
    bool validWeapon(qsizetype pos) const { return pos >= 0 && pos < m_weapons.size(); }

    QUuid m_id;
    QString m_name;
    RoleId m_role = RoleId::Rockerboy;
    int m_roleRank = 0;
    std::array<int, kStatCount> m_stats{};
    std::array<int, kStatCount> m_statsInitial{};
    std::array<int, kSkillCount> m_skills{};
    std::array<QList<SubSkill>, kSkillCount> m_subSkills{};
    QList<WeaponInstance> m_weapons;
    QList<InventoryItem> m_inventory;
    int m_eddies = 0;
    int m_rent = 0;
    std::array<bool, kCyberSectionCount> m_cyberActive{};
    std::array<QList<Implant>, kCyberSectionCount> m_implants{};
    QList<Story> m_stories;
};

} // namespace cyred
