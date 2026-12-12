#include "ui/ImplantDialog.h"

#include "ui/ArrowSpinBox.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>

using namespace Qt::StringLiterals;

ImplantDialog::ImplantDialog(const QString &sectionName, QWidget *parent)
    : QDialog(parent)
    , m_name(new QLineEdit(this))
    , m_humanityLoss(new ArrowSpinBox(this))
    , m_description(new QPlainTextEdit(this))
    , m_buttons(new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this))
{
    setWindowTitle(u"Ajouter un implant — %1"_s.arg(sectionName));

    m_name->setObjectName(u"implantName"_s);
    m_name->setPlaceholderText(u"Nom…"_s);
    m_humanityLoss->setObjectName(u"implantHumanityLoss"_s);
    m_humanityLoss->setRange(0, cyred::Character::kMaxHumanityLoss);
    m_description->setObjectName(u"implantDescription"_s);
    m_description->setPlaceholderText(u"Description…"_s);
    m_description->setTabChangesFocus(true);
    const QFontMetrics fm = fontMetrics();
    m_description->setMinimumSize(fm.averageCharWidth() * 40, fm.lineSpacing() * 5);

    auto *form = new QFormLayout(this);
    form->addRow(u"Nom :"_s, m_name);
    form->addRow(u"Perte d'humanité :"_s, m_humanityLoss);
    form->addRow(u"Description :"_s, m_description);
    form->addRow(m_buttons);

    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_name, &QLineEdit::textChanged, this, &ImplantDialog::updateOkButton);
    updateOkButton();
    m_name->setFocus();
}

cyred::Implant ImplantDialog::implant() const
{
    QString description = m_description->toPlainText();
    qsizetype end = description.size();
    while (end > 0 && description.at(end - 1).isSpace())
        --end;
    description.truncate(end);
    return {m_name->text().trimmed(), m_humanityLoss->value(), description};
}

void ImplantDialog::updateOkButton()
{
    m_buttons->button(QDialogButtonBox::Ok)->setEnabled(!m_name->text().trimmed().isEmpty());
}
