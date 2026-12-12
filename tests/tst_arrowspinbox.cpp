#include "ui/ArrowSpinBox.h"

#include <QApplication>
#include <QLineEdit>
#include <QSignalSpy>
#include <QTest>
#include <QToolButton>

using namespace Qt::StringLiterals;

class TestArrowSpinBox : public QObject
{
    Q_OBJECT

private slots:
    void layout()
    {
        ArrowSpinBox spin;
        spin.setRange(0, 10);
        spin.show();
        QVERIFY(QTest::qWaitForWindowExposed(&spin));

        QCOMPARE(spin.buttonSymbols(), QAbstractSpinBox::NoButtons);
        QToolButton *up = spin.upButton();
        QToolButton *down = spin.downButton();
        QVERIFY(up && down);
        QCOMPARE(up->parentWidget(), &spin);
        QCOMPARE(down->parentWidget(), &spin);
        QCOMPARE(up->arrowType(), Qt::UpArrow);
        QCOMPARE(down->arrowType(), Qt::DownArrow);

        // Stacked vertically, on the right of the edit field, filling the height.
        QCOMPARE(up->x(), down->x());
        QVERIFY(up->y() < down->y());
        QCOMPARE(up->geometry().bottom() + 1, down->y());
        QCOMPARE(up->y(), 0);
        QCOMPARE(down->geometry().bottom(), spin.height() - 1);
        QCOMPARE(up->geometry().right(), spin.width() - 1);
        QVERIFY(spin.findChild<QLineEdit *>()->geometry().right() < up->x());

        // Room is reserved for the arrows.
        QSpinBox plain;
        plain.setRange(0, 10);
        plain.setButtonSymbols(QAbstractSpinBox::NoButtons);
        QVERIFY(spin.sizeHint().width() > plain.sizeHint().width());
        QVERIFY(spin.minimumSizeHint().width() > plain.minimumSizeHint().width());
    }

    void arrowsStep()
    {
        ArrowSpinBox spin;
        spin.setRange(0, 10);
        spin.setValue(4);
        spin.show();
        QVERIFY(QTest::qWaitForWindowExposed(&spin));
        QSignalSpy changed(&spin, &QSpinBox::valueChanged);

        QTest::mouseClick(spin.upButton(), Qt::LeftButton);
        QCOMPARE(spin.value(), 5);
        QTest::mouseClick(spin.downButton(), Qt::LeftButton);
        QTest::mouseClick(spin.downButton(), Qt::LeftButton);
        QCOMPARE(spin.value(), 3);
        QCOMPARE(changed.count(), 3);
        QCOMPARE(spin.upButton()->focusPolicy(), Qt::NoFocus);
        QCOMPARE(spin.downButton()->focusPolicy(), Qt::NoFocus);
    }

    void arrowsDisabledAtBounds()
    {
        ArrowSpinBox spin;
        // Range set after construction, value already at the new maximum: the
        // state must be right once shown.
        spin.setValue(0);
        spin.setRange(0, 0);
        spin.show();
        QVERIFY(QTest::qWaitForWindowExposed(&spin));
        QVERIFY(!spin.upButton()->isEnabled());
        QVERIFY(!spin.downButton()->isEnabled());

        spin.setRange(0, 3);
        spin.setValue(3);
        QVERIFY(!spin.upButton()->isEnabled());
        QVERIFY(spin.downButton()->isEnabled());
        spin.setValue(0);
        QVERIFY(spin.upButton()->isEnabled());
        QVERIFY(!spin.downButton()->isEnabled());
        spin.setValue(1);
        QVERIFY(spin.upButton()->isEnabled());
        QVERIFY(spin.downButton()->isEnabled());

        spin.setReadOnly(true);
        spin.hide();
        spin.show();
        QVERIFY(!spin.upButton()->isEnabled());
        QVERIFY(!spin.downButton()->isEnabled());
    }
};

QTEST_MAIN(TestArrowSpinBox)
#include "tst_arrowspinbox.moc"
