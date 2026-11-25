#pragma once

#include "core/Character.h"
#include "core/DiceRoller.h"

#include <QList>
#include <QMainWindow>

#include <array>
#include <functional>

namespace Ui { class CharacterSheetWindow; }
namespace cyred { class CharacterRepository; struct RollText; }

class QSpinBox;
class QVBoxLayout;
class WheelGuard;

class CharacterSheetWindow : public QMainWindow
{
    Q_OBJECT

public:
    // Asked before removing a non-empty sub-skill; returns true to remove.
    using ConfirmHandler = std::function<bool(const QString &question)>;

    CharacterSheetWindow(const cyred::CharacterRepository &repo, cyred::Character character,
                         QWidget *parent = nullptr);
    ~CharacterSheetWindow() override;

    const cyred::Character &character() const { return m_character; }
    void setConfirmHandler(ConfirmHandler handler) { m_confirm = std::move(handler); }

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

    // Sub-skill rows of each parent skill, in the same order as the model,
    // and the container that holds them (null for non-parent skills).
    std::array<QList<QWidget *>, cyred::kSkillCount> m_subRows;
    std::array<QWidget *, cyred::kSkillCount> m_subContainers{};
};
