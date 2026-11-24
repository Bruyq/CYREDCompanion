#include "core/Character.h"

#include <QTest>

using namespace cyred;
using namespace Qt::StringLiterals;

class TestCharacter : public QObject
{
    Q_OBJECT

private slots:
    void defaults()
    {
        const Character c(u"Johnny"_s);
        QCOMPARE(c.name(), u"Johnny"_s);
        QVERIFY(!c.id().isNull());
        QCOMPARE(c.role(), RoleId::Rockerboy);
        QCOMPARE(c.roleRank(), 0);
        for (const auto &s : kStats)
            QCOMPARE(c.stat(s.stat), 0);
        for (std::size_t i = 0; i < kSkillCount; ++i)
            QCOMPARE(c.skill(i), 0);
    }

    void valuesAreClamped()
    {
        Character c;
        c.setRoleRank(11);
        QCOMPARE(c.roleRank(), 10);
        c.setRoleRank(-3);
        QCOMPARE(c.roleRank(), 0);
        c.setStat(Stat::REF, 42);
        QCOMPARE(c.stat(Stat::REF), 10);
        c.setStat(Stat::REF, -1);
        QCOMPARE(c.stat(Stat::REF), 0);
        c.setStat(Stat::REF, 7);
        QCOMPARE(c.stat(Stat::REF), 7);
        c.setSkill(0, 100);
        QCOMPARE(c.skill(0), 10);
        c.setSkill(0, -100);
        QCOMPARE(c.skill(0), 0);
    }

    void roleChangeUpdatesAbility()
    {
        Character c;
        QCOMPARE(c.roleAbilityName(), u"Charisme irrésistible"_s);
        c.setRole(RoleId::Solo);
        QCOMPARE(c.roleAbilityName(), u"Sens du combat"_s);
        c.setRole(RoleId::Nomad);
        QCOMPARE(c.roleAbilityName(), u"Moto"_s);
    }

    void catalogues()
    {
        QCOMPARE(kSkillCount, std::size_t(66));
        QCOMPARE(kStats.size(), std::size_t(10));
        QCOMPARE(kRoles.size(), std::size_t(10));
        for (const auto &skill : kSkills) {
            QVERIFY(!skill.key.isEmpty());
            QVERIFY(!skill.nameFr.isEmpty());
            QVERIFY(statIndex(skill.stat) < kStatCount);
            QVERIFY(!skillCategoryName(skill.category).isEmpty());
            QCOMPARE(skillIndexFromKey(skill.key).has_value(), true);
        }
        QCOMPARE(skillInfo(*skillIndexFromKey(u"autofire")).stat, Stat::REF);
        QCOMPARE(skillInfo(*skillIndexFromKey(u"concentration")).stat, Stat::WILL);
        QCOMPARE(skillInfo(*skillIndexFromKey(u"conversation")).stat, Stat::EMP);
    }
};

QTEST_APPLESS_MAIN(TestCharacter)
#include "tst_character.moc"
