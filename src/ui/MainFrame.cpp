#include "ui/MainFrame.h"

#include "core/CharacterRepository.h"
#include "ui/CharacterSelectDialog.h"
#include "ui/CharacterSheetWindow.h"

#include <QCloseEvent>
#include <QInputDialog>
#include <QMenuBar>
#include <QMessageBox>
#include <QTabWidget>

using namespace cyred;
using namespace Qt::StringLiterals;

MainFrame::MainFrame(const CharacterRepository &repo, QWidget *parent)
    : QMainWindow(parent)
    , m_repo(repo)
    , m_tabs(new QTabWidget(this))
{
    setWindowTitle(u"CYREDCompanion"_s);

    m_tabs->setTabsClosable(true);
    m_tabs->setMovable(true);
    m_tabs->setDocumentMode(true);
    setCentralWidget(m_tabs);
    connect(m_tabs, &QTabWidget::tabCloseRequested, this, &MainFrame::closeSheet);

    QMenu *file = menuBar()->addMenu(u"Fichier"_s);
    QAction *create = file->addAction(u"Créer un personnage…"_s, this, &MainFrame::createCharacter);
    create->setShortcut(QKeySequence::New);
    QAction *select = file->addAction(u"Sélectionner un personnage…"_s, this, &MainFrame::selectCharacter);
    select->setShortcut(QKeySequence::Open);
    file->addSeparator();
    QAction *quit = file->addAction(u"Quitter"_s, this, &QWidget::close);
    quit->setShortcut(QKeySequence::Quit);

    m_askName = [this]() -> std::optional<QString> {
        bool ok = false;
        const QString name = QInputDialog::getText(this, u"Créer un personnage"_s, u"Nom :"_s,
                                                   QLineEdit::Normal, {}, &ok);
        if (!ok)
            return std::nullopt;
        return name;
    };
    m_pickCharacter = [this]() -> std::optional<QUuid> {
        CharacterSelectDialog dialog(m_repo, this);
        dialog.setOpenCheck([this](const QUuid &id) { return isOpen(id); });
        std::optional<QUuid> chosen;
        connect(&dialog, &CharacterSelectDialog::characterChosen, &dialog, [&](const QUuid &id) {
            chosen = id;
            dialog.accept();
        });
        dialog.exec(); // modal: the main frame stays visible but inactive
        return chosen;
    };
    m_warn = [this](const QString &title, const QString &text) {
        QMessageBox::warning(this, title, text);
    };
}

void MainFrame::createCharacter()
{
    while (const auto name = m_askName()) {
        const auto created = m_repo.create(*name);
        if (created) {
            openCharacter(created->id());
            return;
        }
        m_warn(u"Création impossible"_s, created.error());
    }
}

void MainFrame::selectCharacter()
{
    if (const auto id = m_pickCharacter())
        openCharacter(*id);
}

void MainFrame::openCharacter(const QUuid &id)
{
    if (const int index = indexOf(id); index >= 0) {
        m_tabs->setCurrentIndex(index);
        return;
    }
    auto character = m_repo.load(id);
    if (!character) {
        m_warn(u"Ouverture impossible"_s, u"Le fichier du personnage est illisible."_s);
        return;
    }
    auto *sheet = new CharacterSheetWindow(m_repo, std::move(*character), m_tabs);
    sheet->setWindowFlags(Qt::Widget); // QMainWindow is a top-level window by default
    const int index = m_tabs->addTab(sheet, sheet->character().name());
    connect(sheet, &CharacterSheetWindow::nameChanged, this, [this, sheet](const QString &name) {
        m_tabs->setTabText(m_tabs->indexOf(sheet), name);
    });
    m_tabs->setCurrentIndex(index);
}

void MainFrame::closeSheet(int index)
{
    CharacterSheetWindow *sheet = sheetAt(index);
    if (!sheet)
        return;
    sheet->close(); // commits pending edits and saves
    m_tabs->removeTab(index);
    sheet->deleteLater();
}

bool MainFrame::isOpen(const QUuid &id) const
{
    return indexOf(id) >= 0;
}

CharacterSheetWindow *MainFrame::sheetAt(int index) const
{
    return qobject_cast<CharacterSheetWindow *>(m_tabs->widget(index));
}

int MainFrame::indexOf(const QUuid &id) const
{
    for (int i = 0; i < m_tabs->count(); ++i) {
        if (const auto *sheet = sheetAt(i); sheet && sheet->character().id() == id)
            return i;
    }
    return -1;
}

void MainFrame::closeEvent(QCloseEvent *event)
{
    while (m_tabs->count() > 0)
        closeSheet(m_tabs->count() - 1);
    event->accept();
}
