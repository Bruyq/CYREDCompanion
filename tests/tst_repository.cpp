#include "core/CharacterRepository.h"

#include <QDir>
#include <QFile>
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
        for (std::size_t i = 0; i < kSkillCount; ++i)
            c.setSkill(i, static_cast<int>(i % 11));
        QVERIFY(m_repo->save(c));

        const auto loaded = m_repo->load(c.id());
        QVERIFY(loaded.has_value());
        QCOMPARE(loaded->id(), c.id());
        QCOMPARE(loaded->name(), u"Johnny"_s);
        QCOMPARE(loaded->role(), RoleId::Netrunner);
        QCOMPARE(loaded->roleRank(), 4);
        for (const auto &s : kStats)
            QCOMPARE(loaded->stat(s.stat), c.stat(s.stat));
        for (std::size_t i = 0; i < kSkillCount; ++i)
            QCOMPARE(loaded->skill(i), c.skill(i));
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
        QVERIFY(m_repo->save(*c));
        QFile f(m_repo->filePath(c->id()));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QJsonObject obj = QJsonDocument::fromJson(f.readAll()).object();
        QCOMPARE(obj.value(u"version").toInt(), 1);
        QCOMPARE(obj.value(u"role").toString(), u"rockerboy"_s);
        QCOMPARE(obj.value(u"stats").toObject().size(), 10);
        QCOMPARE(obj.value(u"skills").toObject().value(u"autofire").toInt(), 2);
    }
};

QTEST_APPLESS_MAIN(TestRepository)
#include "tst_repository.moc"
