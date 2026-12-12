#include "ui/InventoryItemDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>

using namespace Qt::StringLiterals;

InventoryItemDialog::InventoryItemDialog(QWidget *parent)
    : QDialog(parent)
    , m_title(new QLineEdit(this))
    , m_description(new QPlainTextEdit(this))
    , m_buttons(new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this))
{
    setWindowTitle(u"Ajouter un objet"_s);

    m_title->setObjectName(u"itemTitle"_s);
    m_title->setPlaceholderText(u"Titre…"_s);
    m_description->setObjectName(u"itemDescription"_s);
    m_description->setPlaceholderText(u"Description…"_s);
    m_description->setTabChangesFocus(true);
    const QFontMetrics fm = fontMetrics();
    m_description->setMinimumSize(fm.averageCharWidth() * 40, fm.lineSpacing() * 5);

    auto *form = new QFormLayout(this);
    form->addRow(u"Titre :"_s, m_title);
    form->addRow(u"Description :"_s, m_description);
    form->addRow(m_buttons);

    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_title, &QLineEdit::textChanged, this, &InventoryItemDialog::updateOkButton);
    updateOkButton();
    m_title->setFocus();
}

cyred::InventoryItem InventoryItemDialog::item() const
{
    QString description = m_description->toPlainText();
    qsizetype end = description.size();
    while (end > 0 && description.at(end - 1).isSpace())
        --end;
    description.truncate(end);
    return {m_title->text().trimmed(), description};
}

void InventoryItemDialog::updateOkButton()
{
    m_buttons->button(QDialogButtonBox::Ok)->setEnabled(!m_title->text().trimmed().isEmpty());
}
