#pragma once

#include "core/Character.h"

#include <QDialog>

#include <functional>

class QDialogButtonBox;
class QLineEdit;
class QPlainTextEdit;

// Pop-up asking for the title and the description (both required) of a new story.
// Validating with a title already used (as told by `titleTaken`) shows a warning
// and keeps the pop-up open.
class StoryDialog : public QDialog
{
    Q_OBJECT

public:
    using TitleCheck = std::function<bool(const QString &title)>;
    // Shows the "title already used" message (a modal QMessageBox by default).
    using WarningHandler = std::function<void(const QString &text)>;

    explicit StoryDialog(TitleCheck titleTaken, QWidget *parent = nullptr);

    void setWarningHandler(WarningHandler handler) { m_warn = std::move(handler); }

    // Title trimmed, description with trailing whitespace removed.
    cyred::Story story() const;

    void done(int result) override;

private:
    void updateOkButton();

    TitleCheck m_titleTaken;
    WarningHandler m_warn;
    QLineEdit *m_title;
    QPlainTextEdit *m_description;
    QDialogButtonBox *m_buttons;
};
