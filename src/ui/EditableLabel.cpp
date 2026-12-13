#include "ui/EditableLabel.h"

#include <QAbstractTextDocumentLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QTextEdit>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace {
constexpr int kMinEditorLines = 3;
}

EditableLabel::EditableLabel(Mode mode, QWidget *parent)
    : QWidget(parent)
    , m_mode(mode)
    , m_label(new QLabel(this))
{
    // Keeps the focus inside the widget when an edit ends with the keyboard.
    setFocusPolicy(Qt::ClickFocus);

    m_label->setObjectName(u"editableLabelText"_s);
    m_label->setTextFormat(Qt::PlainText);
    m_label->setWordWrap(true);
    m_label->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_label->setCursor(Qt::IBeamCursor);
    m_label->setToolTip(u"Cliquer pour modifier"_s);
    m_label->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_label->installEventFilter(this);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_label);

    if (mode == Mode::SingleLine) {
        m_line = new QLineEdit(this);
        m_line->setObjectName(u"editableLabelLine"_s);
        m_line->installEventFilter(this);
        layout->addWidget(m_line);
        connect(m_line, &QLineEdit::returnPressed, this, &EditableLabel::commit);
    } else {
        m_area = new QTextEdit(this);
        m_area->setObjectName(u"editableLabelArea"_s);
        m_area->setAcceptRichText(false);
        m_area->setTabChangesFocus(true);
        m_area->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_area->setToolTip(u"Ctrl+Entrée pour valider, Échap pour annuler"_s);
        m_area->installEventFilter(this);
        layout->addWidget(m_area);
        connect(m_area->document()->documentLayout(), &QAbstractTextDocumentLayout::documentSizeChanged,
                this, &EditableLabel::updateEditorHeight);
        updateEditorHeight();
    }
    editor()->hide();
}

QWidget *EditableLabel::editor() const
{
    return m_line ? static_cast<QWidget *>(m_line) : static_cast<QWidget *>(m_area);
}

void EditableLabel::setText(const QString &text)
{
    m_text = text;
    m_label->setText(text);
    if (m_editing)
        leaveEditing();
}

void EditableLabel::startEditing()
{
    if (m_editing)
        return;
    m_editing = true;
    if (m_line) {
        m_line->setText(m_text);
        m_line->selectAll();
    } else {
        m_area->setPlainText(m_text);
        m_area->moveCursor(QTextCursor::End);
    }
    m_label->hide();
    editor()->show();
    editor()->setFocus(Qt::MouseFocusReason);
}

void EditableLabel::commit()
{
    if (!m_editing)
        return;
    const QString newText = editorText();
    leaveEditing();
    if (newText == m_text)
        return;
    m_text = newText;
    m_label->setText(newText);
    emit textEdited(newText);
}

void EditableLabel::cancel()
{
    if (m_editing)
        leaveEditing();
}

QString EditableLabel::editorText() const
{
    return m_line ? m_line->text() : m_area->toPlainText();
}

void EditableLabel::leaveEditing()
{
    // Cleared first: hiding the focused editor sends a FocusOut that commits again.
    m_editing = false;
    // Ended with the keyboard: keep the focus here rather than jumping to the next field.
    if (editor()->hasFocus())
        setFocus(Qt::OtherFocusReason);
    editor()->hide();
    m_label->show();
}

void EditableLabel::updateEditorHeight()
{
    if (!m_area)
        return;
    const int lines = fontMetrics().lineSpacing() * kMinEditorLines;
    const int content = static_cast<int>(std::ceil(m_area->document()->size().height()));
    const int frame = 2 * m_area->frameWidth();
    m_area->setFixedHeight(std::max(lines, content) + frame);
}

bool EditableLabel::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_label && event->type() == QEvent::MouseButtonPress
        && static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton && isEnabled()) {
        startEditing();
        return true;
    }
    if (watched == editor() && m_editing) {
        if (event->type() == QEvent::FocusOut) {
            // A context menu or a switch to another application keeps the edit going.
            const Qt::FocusReason reason = static_cast<QFocusEvent *>(event)->reason();
            if (reason != Qt::PopupFocusReason && reason != Qt::ActiveWindowFocusReason)
                commit();
        } else if (event->type() == QEvent::KeyPress) {
            const auto *key = static_cast<QKeyEvent *>(event);
            if (key->key() == Qt::Key_Escape) {
                cancel();
                return true;
            }
            if (m_area && (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter)
                && (key->modifiers() & Qt::ControlModifier)) {
                commit();
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}
