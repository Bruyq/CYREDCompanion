#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QTextEdit;

// Text shown as a label that turns into an editor when clicked.
//
// SingleLine edits with a QLineEdit (Enter or focus loss validates), MultiLine
// with a QTextEdit growing with its content (Ctrl+Enter or focus loss validates).
// Escape cancels. When validated text differs from the current one, the label
// shows it and textEdited() is emitted: the owner may refuse it by calling
// setText() with the previous value.
class EditableLabel : public QWidget
{
    Q_OBJECT

public:
    enum class Mode { SingleLine, MultiLine };

    explicit EditableLabel(Mode mode, QWidget *parent = nullptr);

    Mode mode() const { return m_mode; }
    const QString &text() const { return m_text; }
    // Also leaves the edit mode, without emitting textEdited().
    void setText(const QString &text);

    bool isEditing() const { return m_editing; }
    void startEditing();
    // Validates the text being edited (no-op when not editing).
    void commit();
    // Leaves the edit mode and restores the text (no-op when not editing).
    void cancel();

    QLabel *label() const { return m_label; }
    // The QLineEdit (SingleLine) or the QTextEdit (MultiLine).
    QWidget *editor() const;

signals:
    void textEdited(const QString &text);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QString editorText() const;
    void leaveEditing();
    void updateEditorHeight();

    Mode m_mode;
    QString m_text;
    bool m_editing = false;
    QLabel *m_label;
    QLineEdit *m_line = nullptr;
    QTextEdit *m_area = nullptr;
};
