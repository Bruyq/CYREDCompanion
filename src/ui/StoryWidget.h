#pragma once

#include "core/Character.h"

#include <QFrame>

class EditableLabel;
class QToolButton;

// One story of the "Histoires" tab: an arrow that shows or hides the
// description, the title (click to edit), a "−" button, then the description
// (click to edit). Edits are only reported: the owner validates them and calls
// setTitle() / setDescription() with the value to show.
class StoryWidget : public QFrame
{
    Q_OBJECT

public:
    explicit StoryWidget(const cyred::Story &story, QWidget *parent = nullptr);

    QString title() const;
    void setTitle(const QString &title);
    QString description() const;
    void setDescription(const QString &description);

    // Collapsed: description hidden, arrow pointing up. Expanded (default): arrow down.
    bool isCollapsed() const { return m_collapsed; }
    void setCollapsed(bool collapsed);

    EditableLabel *titleEdit() const { return m_title; }
    EditableLabel *descriptionEdit() const { return m_description; }
    QToolButton *toggleButton() const { return m_toggle; }
    QToolButton *removeButton() const { return m_remove; }

signals:
    void titleEdited(const QString &title);
    void descriptionEdited(const QString &description);
    void removeRequested();
    void collapsedChanged(bool collapsed);

private:
    bool m_collapsed = false;
    QToolButton *m_toggle;
    EditableLabel *m_title;
    QToolButton *m_remove;
    EditableLabel *m_description;
};
