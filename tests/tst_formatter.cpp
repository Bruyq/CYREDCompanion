#include "core/RollFormatter.h"
#include "core/SkillCatalog.h"

#include <QTest>

using namespace cyred;
using namespace Qt::StringLiterals;

namespace {
D10Roll normal(int v) { return D10Roll{v, std::nullopt, std::nullopt}; }
D10Roll crit(int b) { return D10Roll{10, b, std::nullopt}; }
D10Roll fumble(int m) { return D10Roll{1, std::nullopt, m}; }

std::size_t autofire() { return *skillIndexFromKey(u"autofire"); }
} // namespace

class TestFormatter : public QObject
{
    Q_OBJECT

private slots:
    void skill_data()
    {
        QTest::addColumn<int>("first");
        QTest::addColumn<int>("second");
        QTest::addColumn<QString>("expected");
        QTest::newRow("normal") << 6 << 0
            << u"Résultat pour la compétence Tir automatique : 6(1d10) + 4(REF) + 2(Niveau compétence) = 12"_s;
        QTest::newRow("10") << 10 << 3
            << u"Résultat pour la compétence Tir automatique : 10(1d10) + 3(1d10) + 4(REF) + 2(Niveau compétence) = 19"_s;
        QTest::newRow("1") << 1 << 5
            << u"Résultat pour la compétence Tir automatique : 1(1d10) - 5(1d10) + 4(REF) + 2(Niveau compétence) = 2"_s;
    }
    void skill()
    {
        QFETCH(int, first);
        QFETCH(int, second);
        QFETCH(QString, expected);
        const D10Roll roll = first == 10 ? crit(second) : first == 1 ? fumble(second) : normal(first);
        QCOMPARE(RollFormatter::skill(autofire(), 4, 2, roll).text(), expected);
    }

    void roleAbility_data()
    {
        QTest::addColumn<int>("first");
        QTest::addColumn<int>("second");
        QTest::addColumn<QString>("expected");
        QTest::newRow("normal") << 4 << 0 << u"Résultat de Charisme irrésistible(Rockeur) : 4(1d10) + 4(Rang) = 8"_s;
        QTest::newRow("10") << 10 << 3 << u"Résultat de Charisme irrésistible(Rockeur) : 10(1d10) + 3(1d10) + 4(Rang) = 17"_s;
        QTest::newRow("1") << 1 << 5 << u"Résultat de Charisme irrésistible(Rockeur) : 1(1d10) - 5(1d10) + 4(Rang) = 0"_s;
    }
    void roleAbility()
    {
        QFETCH(int, first);
        QFETCH(int, second);
        QFETCH(QString, expected);
        const D10Roll roll = first == 10 ? crit(second) : first == 1 ? fumble(second) : normal(first);
        QCOMPARE(RollFormatter::roleAbility(RoleId::Rockerboy, 4, roll).text(), expected);
    }

    void initiative_data()
    {
        QTest::addColumn<int>("first");
        QTest::addColumn<int>("second");
        QTest::addColumn<QString>("expected");
        QTest::newRow("normal") << 9 << 0 << u"Initiative : 9(1d10) + 4(REF) = 13"_s;
        QTest::newRow("10") << 10 << 3 << u"Initiative : 10(1d10) + 3(1d10) + 4(REF) = 17"_s;
        QTest::newRow("1") << 1 << 5 << u"Initiative : 1(1d10) - 5(1d10) + 4(REF) = 0"_s;
    }
    void initiative()
    {
        QFETCH(int, first);
        QFETCH(int, second);
        QFETCH(QString, expected);
        const D10Roll roll = first == 10 ? crit(second) : first == 1 ? fumble(second) : normal(first);
        QCOMPARE(RollFormatter::initiative(4, roll).text(), expected);
    }

    void negativeTotalShownAsIs()
    {
        QCOMPARE(RollFormatter::initiative(0, fumble(8)).text(), u"Initiative : 1(1d10) - 8(1d10) + 0(REF) = -7"_s);
    }

    void htmlBoldsTotal()
    {
        const RollText t = RollFormatter::initiative(4, normal(9));
        QCOMPARE(t.html(), u"Initiative : 9(1d10) + 4(REF) = <b>13</b>"_s);
        QCOMPARE(t.title, u"Initiative"_s);
    }
};

QTEST_APPLESS_MAIN(TestFormatter)
#include "tst_formatter.moc"
