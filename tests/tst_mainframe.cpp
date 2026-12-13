#include "core/CharacterRepository.h"
#include "ui/CharacterSheetWindow.h"
#include "ui/MainFrame.h"

#include <QAction>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QSpinBox>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace cyred;
using namespace Qt::StringLiterals;

class TestMainFrame : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_tmp;
    std::unique_ptr<CharacterRepository> m_repo;
    std::unique_ptr<MainFrame> m_frame;
    QStringList m_names;              // answers of the injected name asker, in order
    int m_askCalls = 0;
    std::optional<QUuid> m_picked;    // answer of the injected character picker
    QStringList m_warnings;

    QUuid createInRepo(const QString &name)
    {
        const auto created = m_repo->create(name);
        return created ? created->id() : QUuid();
    }

private slots:
    void init()
    {
        m_tmp = std::make_unique<QTemporaryDir>();
        QVERIFY(m_tmp->isValid());
        m_repo = std::make_unique<CharacterRepository>(m_tmp->filePath(u"characters"_s));
        m_frame = std::make_unique<MainFrame>(*m_repo);
        m_names.clear();
        m_askCalls = 0;
        m_picked.reset();
        m_warnings.clear();
        m_frame->setNameAsker([this]() -> std::optional<QString> {
            ++m_askCalls;
            if (m_names.isEmpty())
                return std::nullopt;
            return m_names.takeFirst();
        });
        m_frame->setCharacterPicker([this] { return m_picked; });
        m_frame->setWarningHandler([this](const QString &, const QString &text) { m_warnings.append(text); });
        m_frame->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_frame.get()));
    }

    void cleanup()
    {
        m_frame.reset();
        m_repo.reset();
        m_tmp.reset();
    }

    void startsEmptyWithFileMenu()
    {
        QCOMPARE(m_frame->tabs()->count(), 0);
        const auto menus = m_frame->menuBar()->actions();
        QCOMPARE(menus.size(), 1);
        QCOMPARE(menus.first()->text(), u"Fichier"_s);
        QStringList entries;
        for (QAction *a : menus.first()->menu()->actions()) {
            if (!a->isSeparator())
                entries.append(a->text());
        }
        QCOMPARE(entries, (QStringList{u"Créer un personnage…"_s, u"Sélectionner un personnage…"_s,
                                       u"Quitter"_s}));
    }

    void createOpensTab()
    {
        m_names = {u"Johnny"_s};
        m_frame->createCharacter();
        QCOMPARE(m_frame->tabs()->count(), 1);
        QCOMPARE(m_frame->tabs()->tabText(0), u"Johnny"_s);
        QCOMPARE(m_repo->list().size(), 1);
        QVERIFY(m_frame->isOpen(m_repo->list().first().id()));
        // The sheet is embedded, not a separate window.
        QVERIFY(!m_frame->sheetAt(0)->isWindow());
    }

    void createCancelledDoesNothing()
    {
        m_frame->createCharacter();
        QCOMPARE(m_askCalls, 1);
        QCOMPARE(m_frame->tabs()->count(), 0);
        QVERIFY(m_repo->list().isEmpty());
    }

    void createRefusedAsksAgain()
    {
        createInRepo(u"Johnny"_s);
        m_names = {u"Johnny"_s, u"  "_s, u"Alt"_s};
        m_frame->createCharacter();
        QCOMPARE(m_askCalls, 3);
        QCOMPARE(m_warnings.size(), 2);
        QCOMPARE(m_frame->tabs()->count(), 1);
        QCOMPARE(m_frame->tabs()->tabText(0), u"Alt"_s);
    }

    void selectOpensTabOnce()
    {
        const QUuid johnny = createInRepo(u"Johnny"_s);
        const QUuid alt = createInRepo(u"Alt"_s);
        m_picked = johnny;
        m_frame->selectCharacter();
        m_picked = alt;
        m_frame->selectCharacter();
        QCOMPARE(m_frame->tabs()->count(), 2);
        QCOMPARE(m_frame->tabs()->currentIndex(), 1);

        // Re-opening an open character activates its tab.
        m_picked = johnny;
        m_frame->selectCharacter();
        QCOMPARE(m_frame->tabs()->count(), 2);
        QCOMPARE(m_frame->tabs()->currentIndex(), 0);

        m_picked.reset();
        m_frame->selectCharacter();
        QCOMPARE(m_frame->tabs()->count(), 2);
    }

    void renameUpdatesTab()
    {
        m_frame->openCharacter(createInRepo(u"Johnny"_s));
        auto *edit = m_frame->sheetAt(0)->findChild<QLineEdit *>(u"nameEdit"_s);
        QVERIFY(edit);
        edit->setText(u"Silverhand"_s);
        emit edit->editingFinished();
        QCOMPARE(m_frame->tabs()->tabText(0), u"Silverhand"_s);
    }

    void closeTabSaves()
    {
        const QUuid id = createInRepo(u"Johnny"_s);
        m_frame->openCharacter(id);
        // A name still being typed is committed when the tab closes.
        m_frame->sheetAt(0)->findChild<QLineEdit *>(u"nameEdit"_s)->setText(u"Silverhand"_s);
        emit m_frame->tabs()->tabCloseRequested(0);
        QCOMPARE(m_frame->tabs()->count(), 0);
        QVERIFY(!m_frame->isOpen(id));
        const auto loaded = m_repo->load(id);
        QVERIFY(loaded);
        QCOMPARE(loaded->name(), u"Silverhand"_s);
    }

    void closeFrameSavesAll()
    {
        const QUuid johnny = createInRepo(u"Johnny"_s);
        const QUuid alt = createInRepo(u"Alt"_s);
        m_frame->openCharacter(johnny);
        m_frame->openCharacter(alt);
        m_frame->sheetAt(0)->findChild<QLineEdit *>(u"nameEdit"_s)->setText(u"Johnny 2"_s);
        m_frame->sheetAt(1)->findChild<QLineEdit *>(u"nameEdit"_s)->setText(u"Alt 2"_s);
        QVERIFY(m_frame->close());
        QCOMPARE(m_frame->tabs()->count(), 0);
        QCOMPARE(m_repo->load(johnny)->name(), u"Johnny 2"_s);
        QCOMPARE(m_repo->load(alt)->name(), u"Alt 2"_s);
    }
};

QTEST_MAIN(TestMainFrame)
#include "tst_mainframe.moc"
