#pragma once

#include "core/Character.h"
#include "core/DiceRoller.h"

#include <QList>
#include <QMainWindow>

#include <array>
#include <functional>
#include <optional>

namespace Ui { class CharacterSheetWindow; }
namespace cyred { class CharacterRepository; struct RollText; }

class QCheckBox;
class QComboBox;
class QGridLayout;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QSpinBox;
class QToolButton;
class QVBoxLayout;
class StoryWidget;
class WheelGuard;

class CharacterSheetWindow : public QMainWindow
{
    Q_OBJECT

public:
    // Asked before removing a non-empty sub-skill or a weapon; returns true to remove.
    using ConfirmHandler = std::function<bool(const QString &question)>;
    // Shows a roll result (a modal pop-up by default).
    using RollHandler = std::function<void(const cyred::RollText &roll)>;
    // Asks for a new inventory item (a pop-up by default); nullopt = cancelled.
    using ItemEditor = std::function<std::optional<cyred::InventoryItem>()>;
    // Asks for a new implant of a cyberware section (a pop-up by default); nullopt = cancelled.
    using ImplantEditor = std::function<std::optional<cyred::Implant>(std::size_t section)>;
    // Asks for a new story (a pop-up by default); nullopt = cancelled.
    using StoryEditor = std::function<std::optional<cyred::Story>()>;
    // Shows a warning (a modal QMessageBox by default).
    using WarningHandler = std::function<void(const QString &title, const QString &text)>;

    CharacterSheetWindow(const cyred::CharacterRepository &repo, cyred::Character character,
                         QWidget *parent = nullptr);
    ~CharacterSheetWindow() override;

    const cyred::Character &character() const { return m_character; }
    void setConfirmHandler(ConfirmHandler handler) { m_confirm = std::move(handler); }
    void setRollHandler(RollHandler handler) { m_showRoll = std::move(handler); }
    void setItemEditor(ItemEditor editor) { m_editItem = std::move(editor); }
    void setImplantEditor(ImplantEditor editor) { m_editImplant = std::move(editor); }
    void setStoryEditor(StoryEditor editor) { m_editStory = std::move(editor); }
    void setWarningHandler(WarningHandler handler) { m_warn = std::move(handler); }

signals:
    // Emitted after a successful rename from the name field.
    void nameChanged(const QString &name);

protected:
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void buildStats();
    void buildSkills();
    QWidget *buildSkillSection(const cyred::SkillCategoryInfo &category, QWidget *parent);
    void addSubSkillRow(std::size_t parentIndex, qsizetype pos);
    void removeSubSkillRow(std::size_t parentIndex, QWidget *row);
    void updateSkillsMinimumSize();
    void updateScrollMinimumSize(QScrollArea *scroll);
    void buildWeapons();
    void rebuildWeaponSections();
    QWidget *buildWeaponSection(cyred::WeaponCategory category, QWidget *parent);
    void addWeaponRow(QGridLayout *grid, int row, qsizetype pos, QWidget *parent);
    void refreshWeaponRow(qsizetype pos);
    void addSelectedWeapon();
    void removeWeapon(qsizetype pos);
    void attackWithWeapon(qsizetype pos);
    void rollWeaponDamage(qsizetype pos);
    void buildInventory();
    void rebuildInventorySection();
    void addInventoryItem();
    void removeInventoryItem(qsizetype pos);
    void buildCyberware();
    void rebuildCyberSection(std::size_t section);
    void updateHumanityTotal();
    void addImplant(std::size_t section);
    void removeImplant(std::size_t section, qsizetype pos);
    void buildStories();
    void rebuildStories();
    void addStory();
    void removeStory(StoryWidget *widget);
    void editStoryTitle(StoryWidget *widget, const QString &title);
    void editStoryDescription(StoryWidget *widget, const QString &description);
    void applyInitialSize();
    void loadHeader();
    void setupHeaderSizes();
    void commitName();
    void updateAbilityButton();
    void save();
    void showRoll(const cyred::RollText &roll);
    QSpinBox *makeValueSpin(int value, QWidget *parent);

    Ui::CharacterSheetWindow *ui;
    const cyred::CharacterRepository &m_repo;
    cyred::Character m_character;
    cyred::DiceRoller m_roller;
    WheelGuard *m_wheelGuard;
    ConfirmHandler m_confirm;
    RollHandler m_showRoll;
    ItemEditor m_editItem;
    ImplantEditor m_editImplant;
    StoryEditor m_editStory;
    WarningHandler m_warn;

    // Sub-skill rows of each parent skill, in the same order as the model,
    // and the container that holds them (null for non-parent skills).
    std::array<QList<QWidget *>, cyred::kSkillCount> m_subRows;
    std::array<QWidget *, cyred::kSkillCount> m_subContainers{};

    // UI state and widgets of each weapon row, in the same order as the model.
    // The mode and the aim box are not saved.
    struct WeaponRow {
        cyred::WeaponMode mode = cyred::WeaponMode::Normal;
        bool aimed = false;
        QLineEdit *ammo = nullptr;
        QPushButton *reload = nullptr;
        QComboBox *modeCombo = nullptr;
        QCheckBox *aim = nullptr;
        QPushButton *attack = nullptr;
        QPushButton *damage = nullptr;
    };
    QList<WeaponRow> m_weaponRows;
    QComboBox *m_weaponTypeCombo = nullptr;
    // Group boxes "Armes de mêlée" / "Armes à distance" and their current content.
    std::array<QGroupBox *, 2> m_weaponGroups{};
    std::array<QWidget *, 2> m_weaponSections{};

    // Group box "Objets" and its current content.
    QGroupBox *m_inventoryGroup = nullptr;
    QWidget *m_inventorySection = nullptr;

    // Widgets of each cyberware section; `slotList` is rebuilt on every change.
    struct CyberSectionWidgets {
        QGroupBox *group = nullptr;
        QCheckBox *active = nullptr;
        QLabel *count = nullptr;
        QToolButton *add = nullptr;
        QWidget *slotList = nullptr;
    };
    std::array<CyberSectionWidgets, cyred::kCyberSectionCount> m_cyberSections{};
    QLabel *m_humanityTotal = nullptr;

    // Content of the "Histoires" tab, rebuilt when a story is added or removed.
    // Story widgets and their collapsed state (not saved) follow the model order.
    QWidget *m_storiesList = nullptr;
    QWidget *m_storiesSection = nullptr;
    QList<StoryWidget *> m_storyWidgets;
    QList<bool> m_storyCollapsed;
};
