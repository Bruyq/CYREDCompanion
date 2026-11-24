#include "ui/CharacterSheetWindow.h"
#include "ui_CharacterSheetWindow.h"

#include "core/CharacterRepository.h"
#include "core/RollFormatter.h"

#include <QCloseEvent>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>

#include <utility>

using namespace cyred;
using namespace Qt::StringLiterals;

namespace {
QSpinBox *makeValueSpin(int value, QWidget *parent)
{
    auto *spin = new QSpinBox(parent);
    spin->setRange(Character::kMinValue, Character::kMaxValue);
    spin->setValue(value);
    return spin;
}

QString labelWithCode(QStringView name, Stat stat)
{
    return u"%1 (%2)"_s.arg(name, statCode(stat));
}
} // namespace

CharacterSheetWindow::CharacterSheetWindow(const CharacterRepository &repo, Character character,
                                           QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::CharacterSheetWindow)
    , m_repo(repo)
    , m_character(std::move(character))
{
    ui->setupUi(this);

    for (const auto &role : kRoles)
        ui->roleCombo->addItem(role.nameFr.toString(), static_cast<int>(roleIndex(role.id)));

    loadHeader();
    buildStats();
    buildSkills();

    connect(ui->nameEdit, &QLineEdit::editingFinished, this, &CharacterSheetWindow::commitName);
    connect(ui->roleCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (index < 0)
            return;
        m_character.setRole(kRoles[static_cast<std::size_t>(index)].id);
        updateAbilityButton();
        save();
    });
    connect(ui->rankSpin, &QSpinBox::valueChanged, this, [this](int v) {
        m_character.setRoleRank(v);
        save();
    });
    connect(ui->abilityButton, &QPushButton::clicked, this, [this] {
        showRoll(RollFormatter::roleAbility(m_character.role(), m_character.roleRank(), m_roller.roll()));
    });
    connect(ui->initiativeButton, &QPushButton::clicked, this, [this] {
        showRoll(RollFormatter::initiative(m_character.stat(Stat::REF), m_roller.roll()));
    });
}

CharacterSheetWindow::~CharacterSheetWindow()
{
    delete ui;
}

void CharacterSheetWindow::loadHeader()
{
    ui->nameEdit->setText(m_character.name());
    ui->roleCombo->setCurrentIndex(static_cast<int>(roleIndex(m_character.role())));
    ui->rankSpin->setValue(m_character.roleRank());
    updateAbilityButton();
    setWindowTitle(u"%1 — Cyberpunk RED"_s.arg(m_character.name()));
}

void CharacterSheetWindow::buildStats()
{
    constexpr int kColumns = 2;
    for (std::size_t i = 0; i < kStats.size(); ++i) {
        const StatInfo &info = kStats[i];
        const int row = static_cast<int>(i) / kColumns;
        const int col = (static_cast<int>(i) % kColumns) * 2;

        auto *label = new QLabel(labelWithCode(info.nameFr, info.stat), ui->statsGroup);
        auto *spin = makeValueSpin(m_character.stat(info.stat), ui->statsGroup);
        label->setBuddy(spin);
        ui->statsLayout->addWidget(label, row, col);
        ui->statsLayout->addWidget(spin, row, col + 1);

        const Stat stat = info.stat;
        connect(spin, &QSpinBox::valueChanged, this, [this, stat](int v) {
            m_character.setStat(stat, v);
            save();
        });
    }
    ui->statsLayout->setRowStretch(static_cast<int>(kStats.size() / kColumns) + 1, 1);
}

void CharacterSheetWindow::buildSkills()
{
    constexpr int kColumns = 2;
    int groupNumber = 0;
    for (const auto &category : kSkillCategories) {
        auto *group = new QGroupBox(category.nameFr.toString(), ui->skillsContainer);
        auto *layout = new QGridLayout(group);
        int row = 0;
        for (std::size_t i = 0; i < kSkillCount; ++i) {
            const SkillInfo &skill = kSkills[i];
            if (skill.category != category.category)
                continue;

            auto *button = new QPushButton(labelWithCode(skill.nameFr, skill.stat), group);
            button->setToolTip(u"Lancer 1d10 + %1 + niveau"_s.arg(statCode(skill.stat)));
            button->setStyleSheet(u"text-align: left; padding: 2px 6px;"_s);
            auto *spin = makeValueSpin(m_character.skill(i), group);
            layout->addWidget(button, row, 0);
            layout->addWidget(spin, row, 1);
            layout->setColumnStretch(0, 1);
            ++row;

            connect(spin, &QSpinBox::valueChanged, this, [this, i](int v) {
                m_character.setSkill(i, v);
                save();
            });
            connect(button, &QPushButton::clicked, this, [this, i] {
                const Stat stat = kSkills[i].stat;
                showRoll(RollFormatter::skill(i, m_character.stat(stat), m_character.skill(i), m_roller.roll()));
            });
        }
        ui->skillsLayout->addWidget(group, groupNumber / kColumns, groupNumber % kColumns, Qt::AlignTop);
        ++groupNumber;
    }
    ui->skillsLayout->setRowStretch(groupNumber / kColumns + 1, 1);
}

void CharacterSheetWindow::updateAbilityButton()
{
    ui->abilityButton->setText(m_character.roleAbilityName().toString());
}

void CharacterSheetWindow::commitName()
{
    const QString newName = ui->nameEdit->text();
    if (newName.trimmed() == m_character.name())
        return;
    const auto result = m_repo.rename(m_character, newName);
    if (!result) {
        ui->nameEdit->setText(m_character.name());
        QMessageBox::warning(this, u"Renommage impossible"_s, result.error());
        return;
    }
    ui->nameEdit->setText(m_character.name());
    setWindowTitle(u"%1 — Cyberpunk RED"_s.arg(m_character.name()));
}

void CharacterSheetWindow::save()
{
    if (!m_repo.save(m_character))
        statusBar()->showMessage(u"Échec de l'enregistrement dans %1"_s.arg(m_repo.directory()), 5000);
}

void CharacterSheetWindow::showRoll(const RollText &roll)
{
    QMessageBox box(QMessageBox::Information, roll.title, roll.html(), QMessageBox::Ok, this);
    box.setTextFormat(Qt::RichText);
    box.exec();
}

void CharacterSheetWindow::closeEvent(QCloseEvent *event)
{
    commitName();
    save();
    event->accept();
    emit closed();
}
