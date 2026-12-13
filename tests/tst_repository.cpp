#include "core/CharacterRepository.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTest>

using namespace cyred;
using namespace Qt::StringLiterals;

class TestRepository : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_tmp;
    std::unique_ptr<CharacterRepository> m_repo;

private slots:
    void init()
    {
        m_tmp = std::make_unique<QTemporaryDir>();
        QVERIFY(m_tmp->isValid());
        m_repo = std::make_unique<CharacterRepository>(m_tmp->filePath(u"characters"_s));
    }

    void roundTrip()
    {
        auto created = m_repo->create(u"Johnny"_s);
        QVERIFY(created.has_value());
        Character c = *created;
        c.setRole(RoleId::Netrunner);
        c.setRoleRank(4);
        for (const auto &s : kStats)
            c.setStat(s.stat, static_cast<int>(statIndex(s.stat)) + 1);
        c.setStatInitial(Stat::LUCK, 2);
        c.setStatInitial(Stat::EMP, 9);
        for (std::size_t i = 0; i < kSkillCount; ++i)
            c.setSkill(i, static_cast<int>(i % 11));
        const std::size_t lang = *skillIndexFromKey(u"language");
        const std::size_t expert = *skillIndexFromKey(u"local_expert");
        c.addSubSkill(lang, u"Streetslang"_s, 2);
        c.addSubSkill(lang, u"Japonais"_s, 3);
        c.addSubSkill(lang, QString(), 0);
        c.addSubSkill(expert, u"Watson"_s, 4);
        QVERIFY(m_repo->save(c));

        const auto loaded = m_repo->load(c.id());
        QVERIFY(loaded.has_value());
        QCOMPARE(loaded->id(), c.id());
        QCOMPARE(loaded->name(), u"Johnny"_s);
        QCOMPARE(loaded->role(), RoleId::Netrunner);
        QCOMPARE(loaded->roleRank(), 4);
        for (const auto &s : kStats) {
            QCOMPARE(loaded->stat(s.stat), c.stat(s.stat));
            QCOMPARE(loaded->statInitial(s.stat), c.statInitial(s.stat));
        }
        QCOMPARE(loaded->statInitial(Stat::LUCK), 2);
        QCOMPARE(loaded->statInitial(Stat::EMP), 9);
        for (std::size_t i = 0; i < kSkillCount; ++i) {
            QCOMPARE(loaded->skill(i), c.skill(i));
            QCOMPARE(loaded->subSkills(i), c.subSkills(i));
        }
        QCOMPARE(loaded->subSkills(lang).size(), 3);
        QCOMPARE(loaded->subSkills(lang)[1], (SubSkill{u"Japonais"_s, 3}));
    }

    void migrationFromV1()
    {
        const QUuid id = QUuid::createUuid();
        const QByteArray json = R"({
            "version": 1,
            "name": "Old",
            "role": "solo",
            "roleRank": 3,
            "stats": { "INT": 5, "LUCK": 6, "EMP": 7 },
            "skills": { "autofire": 2, "language": 3, "science": 0, "play_instrument": 4 }
        })";
        QFile f(m_repo->filePath(id));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(json);
        f.close();

        const auto c = m_repo->load(id);
        QVERIFY(c.has_value());
        QCOMPARE(c->stat(Stat::INT), 5);
        QCOMPARE(c->stat(Stat::LUCK), 6);
        QCOMPARE(c->statInitial(Stat::LUCK), 6);
        QCOMPARE(c->stat(Stat::EMP), 7);
        QCOMPARE(c->statInitial(Stat::EMP), 7);
        QCOMPARE(c->skill(*skillIndexFromKey(u"autofire")), 2);

        const std::size_t lang = *skillIndexFromKey(u"language");
        QCOMPARE(c->skill(lang), 0);
        QCOMPARE(c->subSkills(lang), (QList<SubSkill>{{QString(), 3}}));
        QVERIFY(c->subSkills(*skillIndexFromKey(u"science")).isEmpty()); // 0 -> no sub-skill
        QCOMPARE(c->subSkills(*skillIndexFromKey(u"play_instrument")), (QList<SubSkill>{{QString(), 4}}));

        // Rewritten in the current format on the next save.
        QVERIFY(m_repo->save(*c));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QJsonObject obj = QJsonDocument::fromJson(f.readAll()).object();
        QCOMPARE(obj.value(u"version").toInt(), 5);
        QVERIFY(!obj.value(u"skills").toObject().contains(u"language"));
        QCOMPARE(obj.value(u"subSkills").toObject().value(u"language").toArray().size(), 1);
        QCOMPARE(obj.value(u"stats").toObject().value(u"LUCK").toObject().value(u"initial").toInt(), 6);
    }

    void malformedSubSkills()
    {
        const QUuid id = QUuid::createUuid();
        const QByteArray json = R"({
            "version": 2,
            "name": "Messy",
            "stats": { "LUCK": { "current": 15 }, "EMP": { "initial": -4, "current": "x" } },
            "subSkills": {
                "language": [ { "level": 3 }, { "name": "Japonais" }, { "name": "Chinois", "level": 99 }, 7 ],
                "autofire": [ { "name": "x", "level": 2 } ],
                "unknown": [ { "name": "y", "level": 1 } ],
                "science": "not an array"
            }
        })";
        QFile f(m_repo->filePath(id));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(json);
        f.close();

        const auto c = m_repo->load(id);
        QVERIFY(c.has_value());
        QCOMPARE(c->stat(Stat::LUCK), 10);
        QCOMPARE(c->statInitial(Stat::LUCK), 0);
        QCOMPARE(c->stat(Stat::EMP), 0);
        QCOMPARE(c->statInitial(Stat::EMP), 0);
        const auto &lang = c->subSkills(*skillIndexFromKey(u"language"));
        QCOMPARE(lang.size(), 4);
        QCOMPARE(lang[0], (SubSkill{QString(), 3}));
        QCOMPARE(lang[1], (SubSkill{u"Japonais"_s, 0}));
        QCOMPARE(lang[2], (SubSkill{u"Chinois"_s, 10}));
        QCOMPARE(lang[3], (SubSkill{QString(), 0}));
        QVERIFY(c->subSkills(*skillIndexFromKey(u"autofire")).isEmpty());
        QVERIFY(c->subSkills(*skillIndexFromKey(u"science")).isEmpty());
    }

    void weaponsRoundTrip()
    {
        auto c = m_repo->create(u"Armed"_s);
        QVERIFY(c);
        const qsizetype pistol = c->addWeapon(u"heavy_pistol");
        c->addWeapon(u"assault_rifle");
        c->addWeapon(u"medium_melee_rod1");
        c->addWeapon(u"bow");
        c->addWeapon(u"heavy_pistol");
        QVERIFY(c->consumeAmmo(pistol, 2));
        QVERIFY(m_repo->save(*c));

        const auto loaded = m_repo->load(c->id());
        QVERIFY(loaded);
        QCOMPARE(loaded->weapons(), c->weapons());
        QCOMPARE(loaded->weapons()[0].ammo, 6);
        QCOMPARE(loaded->weapons()[4].ammo, 8);

        QFile f(m_repo->filePath(c->id()));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QJsonObject obj = QJsonDocument::fromJson(f.readAll()).object();
        QCOMPARE(obj.value(u"version").toInt(), 5);
        const QJsonArray weapons = obj.value(u"weapons").toArray();
        QCOMPARE(weapons.size(), 5);
        QCOMPARE(weapons[0].toObject(), (QJsonObject{{u"type"_s, u"heavy_pistol"_s}, {u"ammo"_s, 6}}));
        QCOMPARE(weapons[1].toObject(), (QJsonObject{{u"type"_s, u"assault_rifle"_s}, {u"ammo"_s, 25}}));
        QCOMPARE(weapons[2].toObject(), (QJsonObject{{u"type"_s, u"medium_melee_rod1"_s}}));
        QCOMPARE(weapons[3].toObject(), (QJsonObject{{u"type"_s, u"bow"_s}}));
    }

    void weaponsMigrationAndTolerance()
    {
        // v2: no weapons.
        const QUuid v2 = QUuid::createUuid();
        {
            QFile f(m_repo->filePath(v2));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(R"({ "version": 2, "name": "Old", "skills": { "handgun": 3 } })");
        }
        const auto old = m_repo->load(v2);
        QVERIFY(old);
        QVERIFY(old->weapons().isEmpty());
        QCOMPARE(old->skill(*skillIndexFromKey(u"handgun")), 3);

        // Unknown type dropped, missing ammo = full, out-of-range ammo clamped.
        const QUuid v3 = QUuid::createUuid();
        {
            QFile f(m_repo->filePath(v3));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(R"({ "version": 3, "name": "Messy", "weapons": [
                { "type": "laser_cannon", "ammo": 3 },
                { "type": "smg" },
                { "type": "heavy_pistol", "ammo": 99 },
                { "type": "medium_pistol", "ammo": -4 },
                { "type": "light_melee_cut", "ammo": 5 },
                { "ammo": 2 },
                "garbage"
            ] })");
        }
        const auto messy = m_repo->load(v3);
        QVERIFY(messy);
        QCOMPARE(messy->weapons(), (QList<WeaponInstance>{
            {u"smg"_s, 30}, {u"heavy_pistol"_s, 8}, {u"medium_pistol"_s, 0}, {u"light_melee_cut"_s, 0}}));
    }

    void listSortedByName()
    {
        QVERIFY(m_repo->create(u"zed"_s));
        QVERIFY(m_repo->create(u"Alice"_s));
        QVERIFY(m_repo->create(u"bob"_s));
        const auto all = m_repo->list();
        QCOMPARE(all.size(), 3);
        QCOMPARE(all[0].name(), u"Alice"_s);
        QCOMPARE(all[1].name(), u"bob"_s);
        QCOMPARE(all[2].name(), u"zed"_s);
    }

    void removeDeletesFile()
    {
        const auto c = m_repo->create(u"Johnny"_s);
        QVERIFY(c);
        QVERIFY(QFile::exists(m_repo->filePath(c->id())));
        QVERIFY(m_repo->remove(c->id()));
        QVERIFY(!QFile::exists(m_repo->filePath(c->id())));
        QVERIFY(m_repo->list().isEmpty());
    }

    void duplicateNameRefused()
    {
        QVERIFY(m_repo->create(u"Johnny"_s));
        QVERIFY(!m_repo->create(u"johnny"_s));
        QVERIFY(!m_repo->create(u"  JOHNNY "_s));
        QVERIFY(!m_repo->create(u""_s));
        QVERIFY(!m_repo->create(u"   "_s));
        QCOMPARE(m_repo->list().size(), 1);

        auto other = m_repo->create(u"Alt"_s);
        QVERIFY(other);
        QVERIFY(!m_repo->rename(*other, u"JOHNNY"_s));
        QCOMPARE(other->name(), u"Alt"_s);
    }

    void tolerantLoading()
    {
        const QUuid id = QUuid::createUuid();
        const QByteArray json = R"({
            "version": 1,
            "id": "ignored",
            "name": "Messy",
            "role": "unknown_role",
            "roleRank": 42,
            "unknownTop": true,
            "stats": { "INT": 15, "REF": -2, "DEX": "x", "FOO": 3 },
            "skills": { "autofire": 2, "persuasion": 99, "not_a_skill": 5 }
        })";
        QFile f(m_repo->filePath(id));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(json);
        f.close();

        const auto c = m_repo->load(id);
        QVERIFY(c.has_value());
        QCOMPARE(c->id(), id);
        QCOMPARE(c->name(), u"Messy"_s);
        QCOMPARE(c->role(), RoleId::Rockerboy);
        QCOMPARE(c->roleRank(), 10);
        QCOMPARE(c->stat(Stat::INT), 10);
        QCOMPARE(c->stat(Stat::REF), 0);
        QCOMPARE(c->stat(Stat::DEX), 0);
        QCOMPARE(c->skill(*skillIndexFromKey(u"autofire")), 2);
        QCOMPARE(c->skill(*skillIndexFromKey(u"persuasion")), 10);
        QCOMPARE(c->skill(*skillIndexFromKey(u"stealth")), 0);
        QCOMPARE(m_repo->list().size(), 1);
    }

    void invalidFileSkipped()
    {
        QFile f(QDir(m_repo->directory()).filePath(QUuid::createUuid().toString(QUuid::WithoutBraces) + u".json"_s));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("not json");
        f.close();
        QVERIFY(m_repo->list().isEmpty());
    }

    void renameKeepsFile()
    {
        auto c = m_repo->create(u"Johnny"_s);
        QVERIFY(c);
        const QString path = m_repo->filePath(c->id());
        QVERIFY(m_repo->rename(*c, u"V"_s));
        QCOMPARE(m_repo->filePath(c->id()), path);
        QCOMPARE(QDir(m_repo->directory()).entryList({u"*.json"_s}, QDir::Files).size(), 1);
        QCOMPARE(m_repo->load(c->id())->name(), u"V"_s);
        // Renaming to the same name with different case is allowed.
        QVERIFY(m_repo->rename(*c, u"v"_s));
    }

    void jsonFormat()
    {
        auto c = m_repo->create(u"Johnny"_s);
        QVERIFY(c);
        c->setSkill(*skillIndexFromKey(u"autofire"), 2);
        c->setStat(Stat::LUCK, 3);
        c->setStatInitial(Stat::LUCK, 6);
        c->addSubSkill(*skillIndexFromKey(u"science"), u"Chimie"_s, 1);
        QVERIFY(m_repo->save(*c));
        QFile f(m_repo->filePath(c->id()));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QJsonObject obj = QJsonDocument::fromJson(f.readAll()).object();
        QCOMPARE(obj.value(u"version").toInt(), 5);
        QCOMPARE(obj.value(u"role").toString(), u"rockerboy"_s);
        const QJsonObject stats = obj.value(u"stats").toObject();
        QCOMPARE(stats.size(), 10);
        QVERIFY(stats.value(u"INT").isDouble());
        QCOMPARE(stats.value(u"LUCK").toObject().value(u"current").toInt(), 3);
        QCOMPARE(stats.value(u"LUCK").toObject().value(u"initial").toInt(), 6);
        QVERIFY(stats.value(u"EMP").isObject());
        QCOMPARE(obj.value(u"skills").toObject().value(u"autofire").toInt(), 2);

        const QJsonObject subSkills = obj.value(u"subSkills").toObject();
        QCOMPARE(subSkills.size(), 4);
        for (const auto key : kParentSkillKeys)
            QVERIFY(subSkills.value(key).isArray());
        const QJsonArray science = subSkills.value(u"science").toArray();
        QCOMPARE(science.size(), 1);
        QCOMPARE(science[0].toObject().value(u"name").toString(), u"Chimie"_s);
        QCOMPARE(science[0].toObject().value(u"level").toInt(), 1);
        QVERIFY(subSkills.value(u"play_instrument").toArray().isEmpty());

        // Inventory always written, empty list included.
        QVERIFY(obj.value(u"inventory").isArray());
        QVERIFY(obj.value(u"inventory").toArray().isEmpty());
    }

    void inventoryRoundTripAndTolerance()
    {
        auto c = m_repo->create(u"Johnny"_s);
        QVERIFY(c);
        c->addItem(u"Medkit"_s, u"Soigne 2d6"_s);
        c->addItem(u"Lampe"_s);
        QVERIFY(m_repo->save(*c));
        const auto loaded = m_repo->load(c->id());
        QVERIFY(loaded);
        QCOMPARE(loaded->inventory(), c->inventory());
        {
            QFile f(m_repo->filePath(c->id()));
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QJsonArray inventory = QJsonDocument::fromJson(f.readAll()).object().value(u"inventory").toArray();
            QCOMPARE(inventory.size(), 2);
            QCOMPARE(inventory[0].toObject(),
                     (QJsonObject{{u"title"_s, u"Medkit"_s}, {u"description"_s, u"Soigne 2d6"_s}}));
        }

        // v3: no inventory.
        const QUuid v3 = QUuid::createUuid();
        {
            QFile f(m_repo->filePath(v3));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(R"({ "version": 3, "name": "Old", "weapons": [ { "type": "smg" } ] })");
        }
        const auto old = m_repo->load(v3);
        QVERIFY(old);
        QVERIFY(old->inventory().isEmpty());
        QCOMPARE(old->weapons().size(), 1);

        // Missing fields = "", non-object entries dropped.
        const QUuid v4 = QUuid::createUuid();
        {
            QFile f(m_repo->filePath(v4));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(R"({ "version": 4, "name": "Messy", "inventory": [
                { "title": "ClÃ©" },
                { "description": "Sans titre" },
                "garbage",
                42
            ] })");
        }
        const auto messy = m_repo->load(v4);
        QVERIFY(messy);
        QCOMPARE(messy->inventory(), (QList<InventoryItem>{{u"ClÃ©"_s, QString()},
                                                          {QString(), u"Sans titre"_s}}));
        QCOMPARE(messy->eddies(), 0); // missing = 0
        QCOMPARE(messy->rent(), 0);
    }

    void storiesRoundTripAndTolerance()
    {
        auto c = m_repo->create(u"Johnny"_s);
        QVERIFY(c);
        QVERIFY(m_repo->save(*c));
        {
            // Always written, empty list included.
            QFile f(m_repo->filePath(c->id()));
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QJsonValue stories = QJsonDocument::fromJson(f.readAll()).object().value(u"stories");
            QVERIFY(stories.isArray());
            QVERIFY(stories.toArray().isEmpty());
        }
        c->addStory(u"Enfance"_s, u"Watson\nOrpheline"_s);
        c->addStory(u"Premier job"_s, u"Livreuse"_s);
        QVERIFY(m_repo->save(*c));
        const auto loaded = m_repo->load(c->id());
        QVERIFY(loaded);
        QCOMPARE(loaded->stories(), c->stories());
        {
            QFile f(m_repo->filePath(c->id()));
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QJsonArray stories = QJsonDocument::fromJson(f.readAll()).object().value(u"stories").toArray();
            QCOMPARE(stories.size(), 2);
            QCOMPARE(stories[0].toObject(),
                     (QJsonObject{{u"title"_s, u"Enfance"_s}, {u"description"_s, u"Watson\nOrpheline"_s}}));
        }

        // v4: no stories.
        const QUuid v4 = QUuid::createUuid();
        {
            QFile f(m_repo->filePath(v4));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(R"({ "version": 4, "name": "Old", "inventory": [ { "title": "Lampe" } ] })");
        }
        const auto old = m_repo->load(v4);
        QVERIFY(old);
        QVERIFY(old->stories().isEmpty());
        QCOMPARE(old->inventory().size(), 1);

        // Non-object entries, empty fields and duplicate titles are dropped.
        const QUuid v5 = QUuid::createUuid();
        {
            QFile f(m_repo->filePath(v5));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(R"({ "version": 5, "name": "Messy", "stories": [
                { "title": "Exil", "description": "Badlands" },
                { "title": "exil", "description": "Doublon" },
                { "title": "Sans description" },
                { "description": "Sans titre" },
                "garbage",
                42
            ] })");
        }
        const auto messy = m_repo->load(v5);
        QVERIFY(messy);
        QCOMPARE(messy->stories(), (QList<Story>{{u"Exil"_s, u"Badlands"_s}}));
    }

    void moneyRoundTripAndTolerance()
    {
        auto c = m_repo->create(u"Johnny"_s);
        QVERIFY(c);
        c->setEddies(4'250);
        c->setRent(800);
        QVERIFY(m_repo->save(*c));
        const auto loaded = m_repo->load(c->id());
        QVERIFY(loaded);
        QCOMPARE(loaded->eddies(), 4'250);
        QCOMPARE(loaded->rent(), 800);
        {
            QFile f(m_repo->filePath(c->id()));
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QJsonObject obj = QJsonDocument::fromJson(f.readAll()).object();
            QCOMPARE(obj.value(u"eddies").toInt(), 4'250);
            QCOMPARE(obj.value(u"rent").toInt(), 800);
        }

        // Negative, too large, rounded, or not a number.
        const QUuid id = QUuid::createUuid();
        {
            QFile f(m_repo->filePath(id));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(R"({ "version": 4, "name": "Messy", "eddies": -30, "rent": 1e12 })");
        }
        auto messy = m_repo->load(id);
        QVERIFY(messy);
        QCOMPARE(messy->eddies(), 0);
        QCOMPARE(messy->rent(), Character::kMaxMoney);
        {
            QFile f(m_repo->filePath(id));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(R"({ "version": 4, "name": "Messy", "eddies": 99.6, "rent": "cher" })");
        }
        messy = m_repo->load(id);
        QVERIFY(messy);
        QCOMPARE(messy->eddies(), 100);
        QCOMPARE(messy->rent(), 0);
    }
};

QTEST_APPLESS_MAIN(TestRepository)
#include "tst_repository.moc"
