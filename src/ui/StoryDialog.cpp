#include "ui/StoryDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>

#include <utility>

using namespace Qt::StringLiterals;

StoryDialog::StoryDialog(TitleCheck titleTaken, QWidget *parent)
    : QDialog(parent)
    , m_titleTaken(std::move(titleTaken))
    , m_title(new QLineEdit(this))
    , m_description(new QPlainTextEdit(this))
    , m_buttons(new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this))
{
    setWindowTitle(u"Ajouter une histoire"_s);
    m_warn = [this](const QString &text) {
        QMessageBox::warning(this, u"Titre déjà utilisé"_s, text);
    };

    m_title->setObjectName(u"storyTitle"_s);
    m_title->setPlaceholderText(u"Titre…"_s);
    m_description->setObjectName(u"storyDescription"_s);
    m_description->setPlaceholderText(u"Description…"_s);
    m_description->setTabChangesFocus(true);
    const QFontMetrics fm = fontMetrics();
    m_description->setMinimumSize(fm.averageCharWidth() * 50, fm.lineSpacing() * 8);

    auto *form = new QFormLayout(this);
    form->addRow(u"Titre :"_s, m_title);
    form->addRow(u"Description :"_s, m_description);
    form->addRow(m_buttons);

    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_title, &QLineEdit::textChanged, this, &StoryDialog::updateOkButton);
    connect(m_description, &QPlainTextEdit::textChanged, this, &StoryDialog::updateOkButton);
    updateOkButton();
    m_title->setFocus();
}

cyred::Story StoryDialog::story() const
{
    QString description = m_description->toPlainText();
    qsizetype end = description.size();
    while (end > 0 && description.at(end - 1).isSpace())
        --end;
    description.truncate(end);
    return {m_title->text().trimmed(), description};
}

void StoryDialog::done(int result)
{
    if (result == QDialog::Accepted) {
        const cyred::Story s = story();
        if (s.title.isEmpty() || s.description.trimmed().isEmpty())
            return;
        if (m_titleTaken && m_titleTaken(s.title)) {
            if (m_warn)
                m_warn(u"Le titre « %1 » est déjà utilisé par une autre histoire."_s.arg(s.title));
            m_title->setFocus();
            m_title->selectAll();
            return;
        }
    }
    QDialog::done(result);
}

void StoryDialog::updateOkButton()
{
    const bool filled = !m_title->text().trimmed().isEmpty()
                        && !m_description->toPlainText().trimmed().isEmpty();
    m_buttons->button(QDialogButtonBox::Ok)->setEnabled(filled);
}
