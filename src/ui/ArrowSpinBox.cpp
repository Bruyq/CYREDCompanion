#include "ui/ArrowSpinBox.h"

#include <QEvent>
#include <QLineEdit>
#include <QStyleOptionSpinBox>
#include <QStylePainter>
#include <QToolButton>

#include <algorithm>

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
} // namespace

ArrowSpinBox::ArrowSpinBox(QWidget *parent)
    : QSpinBox(parent)
    , m_up(makeArrow(Qt::UpArrow, u"arrowUp"_s, u"Augmenter de 1"_s, this))
    , m_down(makeArrow(Qt::DownArrow, u"arrowDown"_s, u"Diminuer de 1"_s, this))
{
    setButtonSymbols(QAbstractSpinBox::NoButtons);
    connect(m_up, &QToolButton::clicked, this, &QSpinBox::stepUp);
    connect(m_down, &QToolButton::clicked, this, &QSpinBox::stepDown);
    connect(this, &QSpinBox::valueChanged, this, &ArrowSpinBox::updateArrows);
    updateArrows();
}

int ArrowSpinBox::arrowsWidth() const
{
    return std::max(12, QSpinBox::sizeHint().height() * 3 / 4);
}

QRect ArrowSpinBox::fieldRect() const
{
    return rect().adjusted(0, 0, -arrowsWidth(), 0);
}

QSize ArrowSpinBox::sizeHint() const
{
    return QSpinBox::sizeHint() + QSize(arrowsWidth(), 0);
}

QSize ArrowSpinBox::minimumSizeHint() const
{
    return QSpinBox::minimumSizeHint() + QSize(arrowsWidth(), 0);
}

void ArrowSpinBox::paintEvent(QPaintEvent *)
{
    QStyleOptionSpinBox opt;
    initStyleOption(&opt);
    opt.rect = fieldRect();
    QStylePainter painter(this);
    painter.drawComplexControl(QStyle::CC_SpinBox, opt);
}

void ArrowSpinBox::resizeEvent(QResizeEvent *event)
{
    QSpinBox::resizeEvent(event);
    updateGeometries();
}

void ArrowSpinBox::showEvent(QShowEvent *event)
{
    QSpinBox::showEvent(event);
    updateGeometries();
    updateArrows();
}

void ArrowSpinBox::changeEvent(QEvent *event)
{
    QSpinBox::changeEvent(event);
    switch (event->type()) {
    case QEvent::StyleChange:
    case QEvent::FontChange:
    case QEvent::LayoutDirectionChange:
        updateGeometries();
        break;
    case QEvent::EnabledChange:
        updateArrows();
        break;
    default:
        break;
    }
}

void ArrowSpinBox::updateGeometries()
{
    QStyleOptionSpinBox opt;
    initStyleOption(&opt);
    opt.rect = fieldRect();
    lineEdit()->setGeometry(style()->subControlRect(QStyle::CC_SpinBox, &opt, QStyle::SC_SpinBoxEditField, this));

    const int x = opt.rect.right() + 1;
    const int w = width() - x;
    const int h = height();
    m_up->setGeometry(x, 0, w, h / 2);
    m_down->setGeometry(x, h / 2, w, h - h / 2);
}

void ArrowSpinBox::updateArrows()
{
    const StepEnabled steps = stepEnabled();
    m_up->setEnabled(steps.testFlag(StepUpEnabled));
    m_down->setEnabled(steps.testFlag(StepDownEnabled));
}
