#pragma once

#include "core/Character.h"
#include "core/DiceRoller.h"

#include <QList>
#include <QMainWindow>

#include <array>
#include <functional>

namespace Ui { class CharacterSheetWindow; }
namespace cyred { class CharacterRepository; struct RollText; }

class QCheckBox;
class QComboBox;
class QGridLayout;
class QGroupBox;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QSpinBox;
class QToolButton;
class QVBoxLayout;
class WheelGuard;

class CharacterSheetWindow : public QMainWindow
{
    Q_OBJECT

public:
    // Asked before removing a non-empty sub-skill or a weapon; returns true to remove.
    using ConfirmHandler = std::function<bool(const QString &question)>;
    // Shows a roll result (a modal pop-up by default).
    using RollHandler = std::function<void(const cyred::RollText &roll)>;

    CharacterSheetWindow(const cyred::CharacterRepository &repo, cyred::Character character,
                         QWidget *parent = nullptr);
    ~CharacterSheetWindow() override;

    const cyred::Character &character() const { return m_character; }
    void setConfirmHandler(ConfirmHandler handler) { m_confirm = std::move(handler); }
    void setRollHandler(RollHandler handler) { m_showRoll = std::move(handler); }

signals:
    void closed();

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
};
