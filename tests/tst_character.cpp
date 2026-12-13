#include "core/Character.h"
#include "core/RollFormatter.h"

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

        QCOMPARE(kParentSkillKeys.size(), std::size_t(4));
        int parents = 0;
        for (std::size_t i = 0; i < kSkillCount; ++i)
            parents += isParentSkill(i) ? 1 : 0;
        QCOMPARE(parents, 4);
        QVERIFY(isParentSkill(*skillIndexFromKey(u"language")));
        QVERIFY(isParentSkill(*skillIndexFromKey(u"science")));
        QVERIFY(isParentSkill(*skillIndexFromKey(u"local_expert")));
        QVERIFY(isParentSkill(*skillIndexFromKey(u"play_instrument")));
        QVERIFY(!isParentSkill(*skillIndexFromKey(u"martial_arts")));
        QVERIFY(!isParentSkill(kSkillCount));
    }

    void luckAndEmpathyHaveTwoValues()
    {
        Character c;
        for (const Stat s : {Stat::LUCK, Stat::EMP}) {
            QVERIFY(Character::hasInitialValue(s));
            QCOMPARE(c.stat(s), 0);
            QCOMPARE(c.statInitial(s), 0);
            c.setStat(s, 8);
            c.setStatInitial(s, 3);
            QCOMPARE(c.stat(s), 8); // current may exceed initial
            QCOMPARE(c.statInitial(s), 3);
            c.setStatInitial(s, 99);
            QCOMPARE(c.statInitial(s), 10);
            QCOMPARE(c.stat(s), 8);
            c.setStatInitial(s, -5);
            QCOMPARE(c.statInitial(s), 0);
        }
    }

    void otherStatsHaveNoInitialValue()
    {
        Character c;
        c.setStat(Stat::REF, 6);
        QVERIFY(!Character::hasInitialValue(Stat::REF));
        QCOMPARE(c.statInitial(Stat::REF), 6);
        c.setStatInitial(Stat::REF, 2);
        QCOMPARE(c.stat(Stat::REF), 6);
        QCOMPARE(c.statInitial(Stat::REF), 6);
    }

    void conversationUsesCurrentEmpathy()
    {
        Character c;
        c.setStat(Stat::EMP, 4);
        c.setStatInitial(Stat::EMP, 9);
        const std::size_t conv = *skillIndexFromKey(u"conversation");
        c.setSkill(conv, 2);
        const Stat stat = skillInfo(conv).stat;
        const RollText r = RollFormatter::skill(conv, c.stat(stat), c.skill(conv), D10Roll{5, {}, {}});
        QCOMPARE(r.text(), u"Résultat pour la compétence Conversation : 5(1d10) + 4(EMP) + 2(Niveau compétence) = 11"_s);
    }

    void parentSkillHasNoLevel()
    {
        Character c;
        const std::size_t lang = *skillIndexFromKey(u"language");
        c.setSkill(lang, 5);
        QCOMPARE(c.skill(lang), 0);
    }

    void subSkills()
    {
        Character c;
        const std::size_t lang = *skillIndexFromKey(u"language");
        QVERIFY(c.subSkills(lang).isEmpty());

        QCOMPARE(c.addSubSkill(lang, u"Streetslang"_s, 2), 0);
        QCOMPARE(c.addSubSkill(lang, u"Japonais"_s, 42), 1);
        QCOMPARE(c.addSubSkill(lang), 2);
        QCOMPARE(c.subSkills(lang).size(), 3);
        QCOMPARE(c.subSkills(lang)[0], (SubSkill{u"Streetslang"_s, 2}));
        QCOMPARE(c.subSkills(lang)[1], (SubSkill{u"Japonais"_s, 10})); // clamped
        QCOMPARE(c.subSkills(lang)[2], (SubSkill{QString(), 0}));
        QVERIFY(c.subSkills(lang)[2].isEmpty());

        c.setSubSkillLevel(lang, 2, -3);
        QCOMPARE(c.subSkills(lang)[2].level, 0);
        c.setSubSkillLevel(lang, 2, 7);
        c.setSubSkillName(lang, 2, u"Espagnol"_s);
        QCOMPARE(c.subSkills(lang)[2], (SubSkill{u"Espagnol"_s, 7}));

        c.removeSubSkill(lang, 1);
        QCOMPARE(c.subSkills(lang).size(), 2);
        QCOMPARE(c.subSkills(lang)[0].name, u"Streetslang"_s);
        QCOMPARE(c.subSkills(lang)[1].name, u"Espagnol"_s);

        // Out-of-range positions are ignored.
        c.removeSubSkill(lang, 5);
        c.setSubSkillLevel(lang, -1, 3);
        c.setSubSkillName(lang, 2, u"x"_s);
        QCOMPARE(c.subSkills(lang).size(), 2);

        // Non-parent skills never get sub-skills.
        const std::size_t autofire = *skillIndexFromKey(u"autofire");
        QCOMPARE(c.addSubSkill(autofire, u"x"_s, 1), -1);
        QVERIFY(c.subSkills(autofire).isEmpty());
    }

    void inventory()
    {
        Character c(u"V"_s);
        QVERIFY(c.inventory().isEmpty());
        QCOMPARE(c.addItem(u"Medkit"_s, u"Soigne 2d6"_s), 0);
        QCOMPARE(c.addItem(u"Lampe"_s), 1);
        QCOMPARE(c.addItem(u"Corde"_s, u"10 m\nsolide"_s), 2);

        // Out-of-range positions are ignored.
        c.removeItem(-1);
        c.removeItem(3);
        QCOMPARE(c.inventory().size(), 3);

        c.removeItem(1);
        QCOMPARE(c.inventory(), (QList<InventoryItem>{{u"Medkit"_s, u"Soigne 2d6"_s},
                                                     {u"Corde"_s, u"10 m\nsolide"_s}}));

        const Character loaded = Character::fromJson(c.toJson());
        QCOMPARE(loaded.inventory(), c.inventory());
    }

    void stories()
    {
        Character c(u"V"_s);
        QVERIFY(c.stories().isEmpty());
        QCOMPARE(c.addStory(u"  Enfance "_s, u"Watson\n\n"_s), 0);
        QCOMPARE(c.addStory(u"Premier job"_s, u"Livreuse"_s), 1);
        QCOMPARE(c.stories(), (QList<Story>{{u"Enfance"_s, u"Watson"_s}, {u"Premier job"_s, u"Livreuse"_s}}));

        // Empty fields and duplicate titles (trimmed, case-insensitive) are refused.
        QCOMPARE(c.addStory(u"  "_s, u"x"_s), -1);
        QCOMPARE(c.addStory(u"Exil"_s, u" \n "_s), -1);
        QCOMPARE(c.addStory(u" ENFANCE"_s, u"x"_s), -1);
        QCOMPARE(c.stories().size(), 2);
        QVERIFY(c.hasStoryTitle(u"enfance "_s));
        QVERIFY(!c.hasStoryTitle(u"enfance"_s, 0));
        QVERIFY(c.hasStoryTitle(u"enfance"_s, 1));
        QVERIFY(!c.hasStoryTitle(u"Exil"_s));

        // Renaming: another story's title refused, own title (other case) accepted.
        QVERIFY(!c.setStoryTitle(0, u"premier JOB"_s));
        QVERIFY(!c.setStoryTitle(0, u"  "_s));
        QVERIFY(!c.setStoryTitle(2, u"Exil"_s));
        QCOMPARE(c.stories().at(0).title, u"Enfance"_s);
        QVERIFY(c.setStoryTitle(0, u" ENFANCE "_s));
        QCOMPARE(c.stories().at(0).title, u"ENFANCE"_s);

        QVERIFY(!c.setStoryDescription(1, u"\n"_s));
        QVERIFY(!c.setStoryDescription(-1, u"x"_s));
        QVERIFY(c.setStoryDescription(1, u"Coursière\nchez Arasaka  "_s));
        QCOMPARE(c.stories().at(1).description, u"Coursière\nchez Arasaka"_s);

        const Character loaded = Character::fromJson(c.toJson());
        QCOMPARE(loaded.stories(), c.stories());

        c.removeStory(-1);
        c.removeStory(2);
        QCOMPARE(c.stories().size(), 2);
        c.removeStory(0);
        QCOMPARE(c.stories(), (QList<Story>{{u"Premier job"_s, u"Coursière\nchez Arasaka"_s}}));
    }

    void money()
    {
        Character c(u"V"_s);
        QCOMPARE(c.eddies(), 0);
        QCOMPARE(c.rent(), 0);
        c.setEddies(12'500);
        c.setRent(1'000);
        QCOMPARE(c.eddies(), 12'500);
        QCOMPARE(c.rent(), 1'000);
        // No debt: clamped to [0, kMaxMoney].
        c.setEddies(-5);
        QCOMPARE(c.eddies(), 0);
        c.setRent(Character::kMaxMoney + 1);
        QCOMPARE(c.rent(), Character::kMaxMoney);

        c.setEddies(2'000'000); // above the 1e6 cap of the other values
        const Character loaded = Character::fromJson(c.toJson());
        QCOMPARE(loaded.eddies(), 2'000'000);
        QCOMPARE(loaded.rent(), Character::kMaxMoney);
    }
};

QTEST_APPLESS_MAIN(TestCharacter)
#include "tst_character.moc"
