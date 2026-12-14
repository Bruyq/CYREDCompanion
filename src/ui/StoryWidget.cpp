#include "ui/StoryWidget.h"

#include "ui/EditableLabel.h"

#include <QGridLayout>
#include <QToolButton>

using namespace Qt::StringLiterals;

StoryWidget::StoryWidget(const cyred::Story &story, QWidget *parent)
    : QFrame(parent)
    , m_toggle(new QToolButton(this))
    , m_title(new EditableLabel(EditableLabel::Mode::SingleLine, this))
    , m_remove(new QToolButton(this))
    , m_description(new EditableLabel(EditableLabel::Mode::MultiLine, this))
{
    setObjectName(u"story"_s);
    setFrameShape(QFrame::StyledPanel);

    m_toggle->setObjectName(u"storyToggle"_s);
    m_toggle->setAutoRaise(true);

    m_title->setObjectName(u"storyTitle"_s);
    QFont bold = m_title->font();
    bold.setBold(true);
    m_title->setFont(bold);
    m_title->setText(story.title);
    m_title->setMinimumWidth(m_title->fontMetrics().averageCharWidth() * 12);

    m_remove->setObjectName(u"storyRemove"_s);
    m_remove->setText(u"−"_s);
    m_remove->setToolTip(u"Supprimer l'histoire"_s);

    m_description->setObjectName(u"storyDescription"_s);
    m_description->setText(story.description);
    m_description->setMinimumWidth(m_description->fontMetrics().averageCharWidth() * 20);

    // Column 0 holds the arrow, so the description is indented under the title.
    auto *grid = new QGridLayout(this);
    grid->addWidget(m_toggle, 0, 0, Qt::AlignTop);
    grid->addWidget(m_title, 0, 1);
    grid->addWidget(m_remove, 0, 2, Qt::AlignTop);
    grid->addWidget(m_description, 1, 1, 1, 2);
    grid->setColumnStretch(1, 1);

    connect(m_toggle, &QToolButton::clicked, this, [this] {
        setCollapsed(!m_collapsed);
        emit collapsedChanged(m_collapsed);
    });
    connect(m_title, &EditableLabel::textEdited, this, &StoryWidget::titleEdited);
    connect(m_description, &EditableLabel::textEdited, this, &StoryWidget::descriptionEdited);
    connect(m_remove, &QToolButton::clicked, this, &StoryWidget::removeRequested);

    setCollapsed(false);
}

QString StoryWidget::title() const
{
    return m_title->text();
}

void StoryWidget::setTitle(const QString &title)
{
    m_title->setText(title);
}

QString StoryWidget::description() const
{
    return m_description->text();
}

void StoryWidget::setDescription(const QString &description)
{
    m_description->setText(description);
}

void StoryWidget::setCollapsed(bool collapsed)
{
    m_collapsed = collapsed;
    if (collapsed)
        m_description->commit();
    m_toggle->setArrowType(collapsed ? Qt::DownArrow : Qt::UpArrow);
    m_toggle->setToolTip(collapsed ? u"Afficher la description"_s : u"Masquer la description"_s);
    m_description->setVisible(!collapsed);
}
