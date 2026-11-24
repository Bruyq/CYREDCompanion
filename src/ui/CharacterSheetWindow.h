#pragma once

#include "core/Character.h"
#include "core/DiceRoller.h"

#include <QMainWindow>

namespace Ui { class CharacterSheetWindow; }
namespace cyred { class CharacterRepository; struct RollText; }

class CharacterSheetWindow : public QMainWindow
{
    Q_OBJECT

public:
    CharacterSheetWindow(const cyred::CharacterRepository &repo, cyred::Character character,
                         QWidget *parent = nullptr);
    ~CharacterSheetWindow() override;

signals:
    void closed();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void buildStats();
    void buildSkills();
    void loadHeader();
    void commitName();
    void updateAbilityButton();
    void save();
    void showRoll(const cyred::RollText &roll);

    Ui::CharacterSheetWindow *ui;
    const cyred::CharacterRepository &m_repo;
    cyred::Character m_character;
    cyred::DiceRoller m_roller;
};
