#include "ui/StatPairEditor.h"

#include "core/Character.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QSpinBox>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

using namespace cyred;
using namespace Qt::StringLiterals;

namespace {
QToolButton *makeArrow(Qt::ArrowType type, const QString &objectName, const QString &tip, QWidget *parent)
{
    auto *button = new QToolButton(parent);
    button->setObjectName(objectName);
    button->setArrowType(type);
    button->setAutoRepeat(true);
    button->setFocusPolicy(Qt::NoFocus);
    button->setToolTip(tip);
    return button;
}

// Adds to `row` a value field named `objectName` followed by its up/down
// buttons stacked vertically. Returns the field.
QSpinBox *addSpinWithArrows(QHBoxLayout *row, const QString &objectName, int value, QWidget *parent)
{
    auto *spin = new QSpinBox(parent);
    spin->setObjectName(objectName);
    spin->setRange(Character::kMinValue, Character::kMaxValue);
    spin->setValue(value);
    spin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    spin->setAlignment(Qt::AlignCenter);

    auto *up = makeArrow(Qt::UpArrow, objectName + u"_up"_s, u"Augmenter de 1"_s, parent);
    auto *down = makeArrow(Qt::DownArrow, objectName + u"_down"_s, u"Diminuer de 1"_s, parent);
    const int height = spin->sizeHint().height();
    const int width = std::max(12, height * 3 / 4);
    up->setFixedSize(width, height / 2);
    down->setFixedSize(width, height - height / 2);

    auto *arrows = new QVBoxLayout;
    arrows->setContentsMargins(0, 0, 0, 0);
    arrows->setSpacing(0);
    arrows->addWidget(up);
    arrows->addWidget(down);

    QObject::connect(up, &QToolButton::clicked, spin, &QSpinBox::stepUp);
    QObject::connect(down, &QToolButton::clicked, spin, &QSpinBox::stepDown);
    const auto updateArrows = [spin, up, down](int v) {
        up->setEnabled(v < spin->maximum());
        down->setEnabled(v > spin->minimum());
    };
    QObject::connect(spin, &QSpinBox::valueChanged, up, updateArrows);
    updateArrows(spin->value());

    row->addWidget(spin, 1);
    row->addLayout(arrows);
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
