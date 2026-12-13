#pragma once

#include <QMainWindow>
#include <QUuid>

#include <functional>
#include <optional>

namespace cyred { class CharacterRepository; }

class CharacterSheetWindow;
class QTabWidget;

// Main window: a "Fichier" menu and one closable tab per open character sheet.
class MainFrame : public QMainWindow
{
    Q_OBJECT

public:
    // Asks for the name of a new character (an input box by default); nullopt = cancelled.
    using NameAsker = std::function<std::optional<QString>()>;
    // Picks an existing character (the selection dialog by default); nullopt = cancelled.
    using CharacterPicker = std::function<std::optional<QUuid>()>;
    // Shows an error message (a modal pop-up by default).
    using WarningHandler = std::function<void(const QString &title, const QString &text)>;

    explicit MainFrame(const cyred::CharacterRepository &repo, QWidget *parent = nullptr);

    void setNameAsker(NameAsker asker) { m_askName = std::move(asker); }
    void setCharacterPicker(CharacterPicker picker) { m_pickCharacter = std::move(picker); }
    void setWarningHandler(WarningHandler handler) { m_warn = std::move(handler); }

    void createCharacter();
    void selectCharacter();
    // Opens the sheet in a new tab, or activates its tab if it is already open.
    void openCharacter(const QUuid &id);
    void closeSheet(int index);

    bool isOpen(const QUuid &id) const;
    QTabWidget *tabs() const { return m_tabs; }
    CharacterSheetWindow *sheetAt(int index) const;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    int indexOf(const QUuid &id) const;

    const cyred::CharacterRepository &m_repo;
    QTabWidget *m_tabs;
    NameAsker m_askName;
    CharacterPicker m_pickCharacter;
    WarningHandler m_warn;
};
