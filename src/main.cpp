#include "core/CharacterRepository.h"
#include "ui/MainFrame.h"

#include <QApplication>

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(u"CYREDCompanion"_s);
    QApplication::setApplicationName(u"CYREDCompanion"_s);

    const cyred::CharacterRepository repo;
    MainFrame frame(repo);
    frame.showMaximized();
    return QApplication::exec();
}
