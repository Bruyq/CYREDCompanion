#include "ui/StatPairEditor.h"

#include "core/Character.h"
#include "ui/ArrowSpinBox.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QStyle>
#include <QToolButton>

using namespace cyred;
using namespace Qt::StringLiterals;

namespace {
// Adds to `row` a value field named `objectName`, with its arrows named
// `<objectName>_up` / `<objectName>_down`. Returns the field.
QSpinBox *addSpinWithArrows(QHBoxLayout *row, const QString &objectName, int value, QWidget *parent)
{
    auto *spin = new ArrowSpinBox(parent);
    spin->setObjectName(objectName);
    spin->upButton()->setObjectName(objectName + u"_up"_s);
    spin->downButton()->setObjectName(objectName + u"_down"_s);
    spin->setRange(Character::kMinValue, Character::kMaxValue);
    spin->setValue(value);
    spin->setAlignment(Qt::AlignCenter);
    row->addWidget(spin, 1);
    return spin;
}
} // namespace

StatPairEditor::StatPairEditor(const QString &code, int current, int initial, QWidget *parent)
    : QWidget(parent)
{
    auto *row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);

    // Non-breaking space before the colon (French typography, no line break).
    auto *currentLabel = new QLabel(u"Actuelle :"_s, this);
    auto *initialLabel = new QLabel(u"Initiale :"_s, this);

    const int gap = style()->layoutSpacing(QSizePolicy::Label, QSizePolicy::SpinBox, Qt::Horizontal);
    const int labelGap = gap > 0 ? gap : 6;

    row->addWidget(currentLabel);
    row->addSpacing(labelGap);
    m_current = addSpinWithArrows(row, u"stat_%1"_s.arg(code), current, this);
    row->addSpacing(2 * labelGap);
    row->addWidget(initialLabel);
    row->addSpacing(labelGap);
    m_initial = addSpinWithArrows(row, u"stat_%1_initial"_s.arg(code), initial, this);

    currentLabel->setBuddy(m_current);
    initialLabel->setBuddy(m_initial);
}
