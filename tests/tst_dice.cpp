#include "core/DiceRoller.h"

#include <QTest>

#include <deque>
#include <memory>

using namespace cyred;

namespace {
// Source returning the scripted values in order; counts how many were drawn.
struct Script {
    std::shared_ptr<std::deque<int>> values;
    std::shared_ptr<int> drawn = std::make_shared<int>(0);

    explicit Script(std::initializer_list<int> v)
        : values(std::make_shared<std::deque<int>>(v)) {}

    DiceRoller::Source source() const
    {
        return [v = values, d = drawn] {
            ++*d;
            if (v->empty())
                return 5; // should never be used by the tests
            const int x = v->front();
            v->pop_front();
            return x;
        };
    }
};
} // namespace

class TestDice : public QObject
{
    Q_OBJECT

private slots:
    void normalRoll()
    {
        Script s{6, 9};
        DiceRoller roller(s.source());
        const D10Roll r = roller.roll();
        QCOMPARE(r.first, 6);
        QVERIFY(!r.bonus);
        QVERIFY(!r.malus);
        QCOMPARE(r.value(), 6);
        QCOMPARE(*s.drawn, 1);
    }

    void criticalSuccess()
    {
        Script s{10, 3};
        DiceRoller roller(s.source());
        const D10Roll r = roller.roll();
        QCOMPARE(r.bonus, std::optional<int>(3));
        QVERIFY(!r.malus);
        QCOMPARE(r.value(), 13);
    }

    void criticalFailure()
    {
        Script s{1, 5};
        DiceRoller roller(s.source());
        const D10Roll r = roller.roll();
        QCOMPARE(r.malus, std::optional<int>(5));
        QVERIFY(!r.bonus);
        QCOMPARE(r.value(), -4);
    }

    void doubleTenNoThirdRoll()
    {
        Script s{10, 10, 7};
        DiceRoller roller(s.source());
        const D10Roll r = roller.roll();
        QCOMPARE(r.value(), 20);
        QCOMPARE(*s.drawn, 2);
    }

    void doubleOneNoThirdRoll()
    {
        Script s{1, 1, 7};
        DiceRoller roller(s.source());
        const D10Roll r = roller.roll();
        QCOMPARE(r.value(), 0);
        QCOMPARE(*s.drawn, 2);
    }

    void defaultSourceInRange()
    {
        for (int i = 0; i < 10'000; ++i) {
            const int v = DiceRoller::defaultSource();
            QVERIFY2(v >= 1 && v <= 10, qPrintable(QString::number(v)));
        }
    }
};

QTEST_APPLESS_MAIN(TestDice)
#include "tst_dice.moc"
