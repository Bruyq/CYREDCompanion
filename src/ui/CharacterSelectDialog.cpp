#include "ui/CharacterSelectDialog.h"
#include "ui_CharacterSelectDialog.h"

#include "core/CharacterRepository.h"

#include <QMessageBox>

using namespace Qt::StringLiterals;

CharacterSelectDialog::CharacterSelectDialog(const cyred::CharacterRepository &repo, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::CharacterSelectDialog)
    , m_repo(repo)
{
    ui->setupUi(this);

    connect(ui->createButton, &QPushButton::clicked, this, &CharacterSelectDialog::createCharacter);
    connect(ui->nameEdit, &QLineEdit::returnPressed, this, &CharacterSelectDialog::createCharacter);
    connect(ui->openButton, &QPushButton::clicked, this, &CharacterSelectDialog::openSelected);
    connect(ui->deleteButton, &QPushButton::clicked, this, &CharacterSelectDialog::deleteSelected);
    connect(ui->characterList, &QListWidget::itemDoubleClicked, this, &CharacterSelectDialog::openSelected);
    connect(ui->characterList, &QListWidget::itemSelectionChanged, this, &CharacterSelectDialog::updateButtons);

    // Enter in the name field must not trigger a default button.
    ui->createButton->setAutoDefault(false);
    ui->openButton->setAutoDefault(false);
    ui->deleteButton->setAutoDefault(false);

    refresh();
}

CharacterSelectDialog::~CharacterSelectDialog()
{
    delete ui;
}

void CharacterSelectDialog::refresh()
{
    ui->characterList->clear();
    for (const auto &c : m_repo.list()) {
        auto *item = new QListWidgetItem(c.name(), ui->characterList);
        item->setData(Qt::UserRole, c.id());
    }
    updateButtons();
}

void CharacterSelectDialog::updateButtons()
{
    const bool hasSelection = !selectedId().isNull();
    ui->openButton->setEnabled(hasSelection);
    ui->deleteButton->setEnabled(hasSelection);
}

QUuid CharacterSelectDialog::selectedId() const
{
    const auto items = ui->characterList->selectedItems();
    if (items.isEmpty())
        return {};
    return items.first()->data(Qt::UserRole).toUuid();
}

void CharacterSelectDialog::createCharacter()
{
    const auto created = m_repo.create(ui->nameEdit->text());
    if (!created) {
        QMessageBox::warning(this, u"Création impossible"_s, created.error());
        return;
    }
    ui->nameEdit->clear();
    emit characterChosen(created->id());
}

void CharacterSelectDialog::openSelected()
{
    const QUuid id = selectedId();
    if (!id.isNull())
        emit characterChosen(id);
}

void CharacterSelectDialog::deleteSelected()
{
    const QUuid id = selectedId();
    if (id.isNull())
        return;
    const QString name = ui->characterList->selectedItems().first()->text();
    if (m_isOpen && m_isOpen(id)) {
        QMessageBox::information(this, u"Suppression impossible"_s,
                                 u"Fermez d'abord la fiche de %1."_s.arg(name));
        return;
    }
    const auto answer = QMessageBox::question(this, u"Supprimer"_s,
                                              u"Supprimer définitivement %1 ?"_s.arg(name));
    if (answer != QMessageBox::Yes)
        return;
    if (!m_repo.remove(id))
        QMessageBox::warning(this, u"Suppression impossible"_s,
                             u"Le fichier de %1 n'a pas pu être supprimé."_s.arg(name));
    refresh();
}
