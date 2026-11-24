#include "core/CharacterRepository.h"
#include "ui/CharacterSelectDialog.h"
#include "ui/CharacterSheetWindow.h"

#include <QApplication>
#include <QMessageBox>

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(u"CYREDCompanion"_s);
    QApplication::setApplicationName(u"CYREDCompanion"_s);
    // Windows are swapped (select dialog <-> sheet); quit explicitly instead.
    QApplication::setQuitOnLastWindowClosed(false);

    const cyred::CharacterRepository repo;
    CharacterSelectDialog selectDialog(repo);

    QObject::connect(&selectDialog, &CharacterSelectDialog::characterChosen, &selectDialog,
                     [&](const QUuid &id) {
        auto character = repo.load(id);
        if (!character) {
            QMessageBox::warning(&selectDialog, u"Ouverture impossible"_s,
                                 u"Le fichier du personnage est illisible."_s);
            selectDialog.refresh();
            return;
        }
        auto *sheet = new CharacterSheetWindow(repo, std::move(*character));
        sheet->setAttribute(Qt::WA_DeleteOnClose);
        QObject::connect(sheet, &CharacterSheetWindow::closed, &selectDialog, [&] {
            selectDialog.refresh();
            selectDialog.show();
        });
        selectDialog.hide();
        sheet->show();
    });
    QObject::connect(&selectDialog, &QDialog::finished, &app, &QApplication::quit);

    selectDialog.show();
    return QApplication::exec();
}
