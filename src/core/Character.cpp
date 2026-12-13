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

// Reads an amount of money: any numeric value, rounded and clamped; anything else is 0.
int readMoney(const QJsonValue &v)
{
    if (!v.isDouble())
        return 0;
    const double d = std::clamp(v.toDouble(), 0.0, static_cast<double>(Character::kMaxMoney));
    return static_cast<int>(d + 0.5);
}

QString withoutTrailingSpaces(const QString &text)
{
    qsizetype end = text.size();
    while (end > 0 && text.at(end - 1).isSpace())
        --end;
    return text.left(end);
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

int Character::clampMoney(int v)
{
    return std::clamp(v, 0, kMaxMoney);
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

qsizetype Character::addWeapon(QStringView typeId)
{
    const auto idx = weaponIndexFromKey(typeId);
    if (!idx)
        return -1;
    m_weapons.append(WeaponInstance{typeId.toString(), weaponInfo(*idx).magazine});
    return m_weapons.size() - 1;
}

void Character::removeWeapon(qsizetype pos)
{
    if (validWeapon(pos))
        m_weapons.removeAt(pos);
}

std::size_t Character::weaponIndex(qsizetype pos) const
{
    return weaponIndexFromKey(m_weapons.at(pos).typeId).value_or(0);
}

void Character::setWeaponAmmo(qsizetype pos, int ammo)
{
    if (validWeapon(pos))
        m_weapons[pos].ammo = std::clamp(ammo, 0, weaponInfo(weaponIndex(pos)).magazine);
}

void Character::reloadWeapon(qsizetype pos)
{
    if (validWeapon(pos))
        m_weapons[pos].ammo = weaponInfo(weaponIndex(pos)).magazine;
}

bool Character::consumeAmmo(qsizetype pos, int count)
{
    if (!validWeapon(pos))
        return false;
    if (weaponInfo(weaponIndex(pos)).magazine <= 0)
        return true;
    if (m_weapons[pos].ammo < count)
        return false;
    m_weapons[pos].ammo -= count;
    return true;
}

qsizetype Character::addItem(const QString &title, const QString &description)
{
    m_inventory.append(InventoryItem{title, description});
    return m_inventory.size() - 1;
}

void Character::removeItem(qsizetype pos)
{
    if (pos >= 0 && pos < m_inventory.size())
        m_inventory.removeAt(pos);
}

bool Character::setCyberSectionActive(std::size_t section, bool active)
{
    if (!active && !m_implants.at(section).isEmpty())
        return false;
    m_cyberActive.at(section) = active;
    return true;
}

qsizetype Character::addImplant(std::size_t section, const QString &name, int humanityLoss,
                                const QString &description)
{
    if (!m_cyberActive.at(section) || m_implants[section].size() >= kCyberSections[section].slotCount)
        return -1;
    m_implants[section].append(Implant{name, std::clamp(humanityLoss, 0, kMaxHumanityLoss), description});
    return m_implants[section].size() - 1;
}

void Character::removeImplant(std::size_t section, qsizetype pos)
{
    if (pos >= 0 && pos < m_implants.at(section).size())
        m_implants[section].removeAt(pos);
}

int Character::totalHumanityLoss() const
{
    int total = 0;
    for (const auto &list : m_implants)
        for (const auto &implant : list)
            total += implant.humanityLoss;
    return total;
}

bool Character::hasStoryTitle(const QString &title, qsizetype exceptPos) const
{
    const QString wanted = title.trimmed();
    for (qsizetype pos = 0; pos < m_stories.size(); ++pos)
        if (pos != exceptPos && m_stories[pos].title.compare(wanted, Qt::CaseInsensitive) == 0)
            return true;
    return false;
}

qsizetype Character::addStory(const QString &title, const QString &description)
{
    const QString t = title.trimmed();
    const QString d = withoutTrailingSpaces(description);
    if (t.isEmpty() || d.trimmed().isEmpty() || hasStoryTitle(t))
        return -1;
    m_stories.append(Story{t, d});
    return m_stories.size() - 1;
}

bool Character::setStoryTitle(qsizetype pos, const QString &title)
{
    const QString t = title.trimmed();
    if (pos < 0 || pos >= m_stories.size() || t.isEmpty() || hasStoryTitle(t, pos))
        return false;
    m_stories[pos].title = t;
    return true;
}

bool Character::setStoryDescription(qsizetype pos, const QString &description)
{
    const QString d = withoutTrailingSpaces(description);
    if (pos < 0 || pos >= m_stories.size() || d.trimmed().isEmpty())
        return false;
    m_stories[pos].description = d;
    return true;
}

void Character::removeStory(qsizetype pos)
{
    if (pos >= 0 && pos < m_stories.size())
        m_stories.removeAt(pos);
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

    QJsonArray weapons;
    for (const auto &weapon : m_weapons) {
        QJsonObject w{{u"type"_s, weapon.typeId}};
        if (weaponInfo(weaponIndexFromKey(weapon.typeId).value_or(0)).magazine > 0)
            w.insert(u"ammo"_s, weapon.ammo);
        weapons.append(w);
    }

    QJsonArray inventory;
    for (const auto &item : m_inventory)
        inventory.append(QJsonObject{{u"title"_s, item.title}, {u"description"_s, item.description}});

    QJsonObject obj;
    obj.insert(u"version"_s, kFormatVersion);
    obj.insert(u"id"_s, m_id.toString(QUuid::WithoutBraces));
    obj.insert(u"name"_s, m_name);
    obj.insert(u"role"_s, roleInfo(m_role).key.toString());
    obj.insert(u"roleRank"_s, m_roleRank);
    obj.insert(u"stats"_s, stats);
    obj.insert(u"skills"_s, skills);
    obj.insert(u"subSkills"_s, subSkills);
    obj.insert(u"weapons"_s, weapons);
    obj.insert(u"inventory"_s, inventory);
    obj.insert(u"eddies"_s, m_eddies);
    obj.insert(u"rent"_s, m_rent);

    QJsonObject cyberware;
    for (std::size_t i = 0; i < kCyberSectionCount; ++i) {
        QJsonArray implants;
        for (const auto &implant : m_implants[i])
            implants.append(QJsonObject{{u"name"_s, implant.name},
                                        {u"humanityLoss"_s, implant.humanityLoss},
                                        {u"description"_s, implant.description}});
        cyberware.insert(kCyberSections[i].key.toString(),
                         QJsonObject{{u"active"_s, m_cyberActive[i]}, {u"implants"_s, implants}});
    }
    obj.insert(u"cyberware"_s, cyberware);

    QJsonArray stories;
    for (const auto &story : m_stories)
        stories.append(QJsonObject{{u"title"_s, story.title}, {u"description"_s, story.description}});
    obj.insert(u"stories"_s, stories);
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

    // v2: no "weapons" key, the list stays empty. Unknown types are dropped.
    const QJsonArray weapons = obj.value(u"weapons").toArray();
    for (const QJsonValue &entry : weapons) {
        const QJsonObject w = entry.toObject();
        const qsizetype pos = c.addWeapon(w.value(u"type").toString());
        if (pos < 0)
            continue;
        if (w.contains(u"ammo")) // missing ammo = full magazine
            c.setWeaponAmmo(pos, readInt(w.value(u"ammo")));
    }

    // v1-v3: no "inventory" key, the list stays empty. Non-object entries are dropped.
    const QJsonArray inventory = obj.value(u"inventory").toArray();
    for (const QJsonValue &entry : inventory) {
        if (!entry.isObject())
            continue;
        const QJsonObject item = entry.toObject();
        c.addItem(item.value(u"title").toString(), item.value(u"description").toString());
    }
    c.m_eddies = readMoney(obj.value(u"eddies"));
    c.m_rent = readMoney(obj.value(u"rent"));

    // Unknown sections and non-object entries are ignored. A section holding
    // implants is active whatever its flag; extra implants beyond the slots are dropped.
    const QJsonObject cyberware = obj.value(u"cyberware").toObject();
    for (auto it = cyberware.begin(); it != cyberware.end(); ++it) {
        const auto idx = cyberSectionIndexFromKey(it.key());
        if (!idx || !it.value().isObject())
            continue;
        const QJsonObject section = it.value().toObject();
        const QJsonArray implants = section.value(u"implants").toArray();
        bool hasImplant = false;
        for (const QJsonValue &entry : implants)
            hasImplant = hasImplant || entry.isObject();
        c.setCyberSectionActive(*idx, section.value(u"active").toBool() || hasImplant);
        for (const QJsonValue &entry : implants) {
            if (!entry.isObject())
                continue;
            const QJsonObject implant = entry.toObject();
            c.addImplant(*idx, implant.value(u"name").toString(), readInt(implant.value(u"humanityLoss")),
                         implant.value(u"description").toString());
        }
    }

    // v1-v4: no "stories" key, the list stays empty. Non-object entries, empty
    // fields and duplicate titles are dropped.
    const QJsonArray stories = obj.value(u"stories").toArray();
    for (const QJsonValue &entry : stories) {
        if (!entry.isObject())
            continue;
        const QJsonObject story = entry.toObject();
        c.addStory(story.value(u"title").toString(), story.value(u"description").toString());
    }

    return c;
}

} // namespace cyred
