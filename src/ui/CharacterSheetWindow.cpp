#include "ui/CharacterSheetWindow.h"
#include "ui_CharacterSheetWindow.h"

#include "core/CharacterRepository.h"
#include "core/ColumnSplit.h"
#include "core/RollFormatter.h"
#include "core/WeaponAttack.h"
#include "ui/ArrowSpinBox.h"
#include "ui/ImplantDialog.h"
#include "ui/InventoryItemDialog.h"
#include "ui/EditableLabel.h"
#include "ui/StatPairEditor.h"
#include "ui/StoryDialog.h"
#include "ui/StoryWidget.h"
#include "ui/WheelGuard.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QSpinBox>
#include <QStandardItemModel>
#include <QStatusBar>
#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>
#include <vector>

using namespace cyred;
using namespace Qt::StringLiterals;

namespace {
constexpr int kSkillColumns = 3;
constexpr int kMinVisibleSkillRows = 5;

QString labelWithCode(QStringView name, Stat stat)
{
    return u"%1 (%2)"_s.arg(name, statCode(stat));
}

// Width of `chars` average characters in the widget's font.
int charsWidth(const QWidget *w, int chars)
{
    return w->fontMetrics().averageCharWidth() * chars;
}

const QString kNoAmmo = u"—"_s;

// Read-only field framed like an input, never focused. Its minimum width fits `widest`.
QLineEdit *makeReadOnlyField(const QString &text, const QString &objectName, const QString &widest,
                             QWidget *parent)
{
    auto *field = new QLineEdit(text, parent);
    field->setObjectName(objectName);
    field->setReadOnly(true);
    field->setFocusPolicy(Qt::NoFocus);
    const int frame = 2 * field->style()->pixelMetric(QStyle::PM_DefaultFrameWidth, nullptr, field);
    field->setMinimumWidth(field->fontMetrics().horizontalAdvance(widest) + frame + charsWidth(field, 2));
    return field;
}

QString weaponTooltip(std::size_t weaponIndex)
{
    const WeaponInfo &info = weaponInfo(weaponIndex);
    QStringList lines{u"Compétence : %1"_s.arg(skillInfo(weaponSkillIndex(weaponIndex)).nameFr)};
    if (info.range)
        lines << u"Table de portée : %1"_s.arg(info.range->nameFr);
    if (info.category == WeaponCategory::Ranged) {
        QStringList alt;
        for (const WeaponMode mode : availableModes(weaponIndex))
            if (mode != WeaponMode::Normal)
                alt << weaponModeName(mode).toString();
        lines << u"Modes alternatifs : %1"_s.arg(alt.isEmpty() ? u"aucun"_s : alt.join(u", "_s));
    }
    return lines.join(u'\n');
}

constexpr std::size_t categorySlot(WeaponCategory c)
{
    return c == WeaponCategory::Melee ? 0 : 1;
}
} // namespace

CharacterSheetWindow::CharacterSheetWindow(const CharacterRepository &repo, Character character,
                                           QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::CharacterSheetWindow)
    , m_repo(repo)
    , m_character(std::move(character))
    , m_wheelGuard(new WheelGuard(this))
{
    ui->setupUi(this);

    m_confirm = [this](const QString &question) {
        return QMessageBox::question(this, u"Confirmer la suppression"_s, question,
                                     QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
               == QMessageBox::Yes;
    };
    m_showRoll = [this](const RollText &roll) {
        QMessageBox box(QMessageBox::Information, roll.title, roll.html(), QMessageBox::Ok, this);
        box.setTextFormat(Qt::RichText);
        box.exec();
    };
    m_editItem = [this]() -> std::optional<InventoryItem> {
        InventoryItemDialog dialog(this);
        if (dialog.exec() != QDialog::Accepted)
            return std::nullopt;
        return dialog.item();
    };
    m_editImplant = [this](std::size_t section) -> std::optional<Implant> {
        ImplantDialog dialog(cyberSectionInfo(section).nameFr.toString(), this);
        if (dialog.exec() != QDialog::Accepted)
            return std::nullopt;
        return dialog.implant();
    };
    m_editStory = [this]() -> std::optional<Story> {
        StoryDialog dialog([this](const QString &title) { return m_character.hasStoryTitle(title); }, this);
        if (dialog.exec() != QDialog::Accepted)
            return std::nullopt;
        return dialog.story();
    };
    m_warn = [this](const QString &title, const QString &text) {
        // Deferred: the warning may come from a focus change (end of an in-place
        // edit), during which a modal pop-up would disturb the focus handling.
        QTimer::singleShot(0, this, [this, title, text] { QMessageBox::warning(this, title, text); });
    };

    for (const auto &role : kRoles)
        ui->roleCombo->addItem(role.nameFr.toString(), static_cast<int>(roleIndex(role.id)));
    m_wheelGuard->protect(ui->roleCombo);
    m_wheelGuard->protect(ui->rankSpin);

    loadHeader();
    setupHeaderSizes();
    buildStats();
    buildSkills();
    buildWeapons();
    buildInventory();
    buildCyberware();
    buildStories();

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

    applyInitialSize();
}

CharacterSheetWindow::~CharacterSheetWindow()
{
    // Children are destroyed by ~QWidget, after this destructor: a focused line
    // edit would then emit editingFinished into a half-destroyed window.
    ui->skillsContainer->removeEventFilter(this);
    ui->weaponsContainer->removeEventFilter(this);
    ui->inventoryContainer->removeEventFilter(this);
    ui->cyberwareContainer->removeEventFilter(this);
    ui->storiesContainer->removeEventFilter(this);
    for (QObject *child : findChildren<QObject *>())
        QObject::disconnect(child, nullptr, this, nullptr);
    delete ui;
}

QSpinBox *CharacterSheetWindow::makeValueSpin(int value, QWidget *parent)
{
    auto *spin = new ArrowSpinBox(parent);
    spin->setRange(Character::kMinValue, Character::kMaxValue);
    spin->setValue(value);
    m_wheelGuard->protect(spin);
    return spin;
}

void CharacterSheetWindow::loadHeader()
{
    ui->nameEdit->setText(m_character.name());
    ui->roleCombo->setCurrentIndex(static_cast<int>(roleIndex(m_character.role())));
    ui->rankSpin->setValue(m_character.roleRank());
    updateAbilityButton();
    setWindowTitle(u"%1 — Cyberpunk RED"_s.arg(m_character.name()));
}

void CharacterSheetWindow::setupHeaderSizes()
{
    // The ability button must fit the longest of the 10 ability names, so that
    // changing class never grows the window nor truncates the label.
    const QString current = ui->abilityButton->text();
    int widest = 0;
    for (const auto &role : kRoles) {
        ui->abilityButton->setText(role.abilityFr.toString());
        widest = std::max(widest, ui->abilityButton->sizeHint().width());
    }
    ui->abilityButton->setText(current);
    ui->abilityButton->setMinimumWidth(widest);

    // Fields may grow with the window, up to a reasonable width.
    ui->nameEdit->setMinimumWidth(charsWidth(ui->nameEdit, 16));
    ui->nameEdit->setMaximumWidth(charsWidth(ui->nameEdit, 40));
    ui->roleCombo->setMaximumWidth(std::max(ui->roleCombo->minimumSizeHint().width(),
                                            charsWidth(ui->roleCombo, 30)));
    ui->abilityButton->setMaximumWidth(std::max(widest, charsWidth(ui->abilityButton, 40)));
    ui->rankSpin->setMaximumWidth(std::max(ui->rankSpin->minimumSizeHint().width(),
                                           charsWidth(ui->rankSpin, 10)));
    for (QWidget *w : {static_cast<QWidget *>(ui->nameEdit), static_cast<QWidget *>(ui->roleCombo),
                       static_cast<QWidget *>(ui->abilityButton), static_cast<QWidget *>(ui->rankSpin)})
        w->setSizePolicy(QSizePolicy::Expanding, w->sizePolicy().verticalPolicy());
    ui->headerLayout->setColumnStretch(1, 1);
    ui->headerLayout->setColumnStretch(3, 1);
}

void CharacterSheetWindow::buildStats()
{
    constexpr int kColumns = 5;
    int widestCell = 0;
    for (std::size_t i = 0; i < kStats.size(); ++i) {
        const StatInfo &info = kStats[i];
        const Stat stat = info.stat;
        const int row = static_cast<int>(i) / kColumns;
        const int col = static_cast<int>(i) % kColumns;

        auto *cell = new QVBoxLayout;
        auto *label = new QLabel(labelWithCode(info.nameFr, stat), ui->statsGroup);
        cell->addWidget(label);

        QSpinBox *current = nullptr;
        QWidget *editor = nullptr;
        if (Character::hasInitialValue(stat)) {
            auto *pair = new StatPairEditor(info.code.toString(), m_character.stat(stat),
                                            m_character.statInitial(stat), ui->statsGroup);
            current = pair->currentSpin();
            QSpinBox *initial = pair->initialSpin();
            m_wheelGuard->protect(current);
            m_wheelGuard->protect(initial);
            connect(initial, &QSpinBox::valueChanged, this, [this, stat](int v) {
                m_character.setStatInitial(stat, v);
                save();
            });
            editor = pair;
        } else {
            current = makeValueSpin(m_character.stat(stat), ui->statsGroup);
            current->setObjectName(u"stat_%1"_s.arg(info.code));
            editor = current;
        }
        connect(current, &QSpinBox::valueChanged, this, [this, stat](int v) {
            m_character.setStat(stat, v);
            save();
        });
        label->setBuddy(current);
        cell->addStretch(1);
        cell->addWidget(editor);
        cell->addStretch(1);
        ui->statsLayout->addLayout(cell, row, col);
        widestCell = std::max(widestCell, cell->minimumSize().width());
    }
    // Same width for every cell.
    for (int c = 0; c < kColumns; ++c) {
        ui->statsLayout->setColumnStretch(c, 1);
        ui->statsLayout->setColumnMinimumWidth(c, widestCell);
    }
}

QWidget *CharacterSheetWindow::buildSkillSection(const SkillCategoryInfo &category, QWidget *parent)
{
    auto *group = new QGroupBox(category.nameFr.toString(), parent);
    auto *layout = new QGridLayout(group);
    layout->setColumnStretch(0, 1);
    const int spinWidth = ArrowSpinBox().sizeHint().width();
    int row = 0;
    for (std::size_t i = 0; i < kSkillCount; ++i) {
        const SkillInfo &skill = kSkills[i];
        if (skill.category != category.category)
            continue;

        if (isParentSkill(i)) {
            auto *label = new QLabel(labelWithCode(skill.nameFr, skill.stat), group);
            auto *add = new QToolButton(group);
            add->setText(u"+"_s);
            add->setObjectName(u"addSubSkill_%1"_s.arg(skill.key));
            add->setToolTip(u"Ajouter une sous-compétence"_s);
            add->setFixedWidth(spinWidth);
            layout->addWidget(label, row, 0);
            layout->addWidget(add, row, 1);
            ++row;

            auto *container = new QWidget(group);
            container->setObjectName(u"subSkills_%1"_s.arg(skill.key));
            auto *subLayout = new QVBoxLayout(container);
            subLayout->setContentsMargins(0, 0, 0, 0);
            layout->addWidget(container, row, 0, 1, 2);
            ++row;
            m_subContainers[i] = container;
            for (qsizetype pos = 0; pos < m_character.subSkills(i).size(); ++pos)
                addSubSkillRow(i, pos);
            container->setVisible(!m_subRows[i].isEmpty());

            connect(add, &QToolButton::clicked, this, [this, i] {
                const qsizetype pos = m_character.addSubSkill(i);
                addSubSkillRow(i, pos);
                m_subContainers[i]->setVisible(true);
                updateSkillsMinimumSize();
                save();
                m_subRows[i].last()->findChild<QLineEdit *>(u"subSkillName"_s)->setFocus();
            });
            continue;
        }

        auto *button = new QPushButton(labelWithCode(skill.nameFr, skill.stat), group);
        button->setToolTip(u"Lancer 1d10 + %1 + niveau"_s.arg(statCode(skill.stat)));
        button->setStyleSheet(u"text-align: left; padding: 2px 6px;"_s);
        auto *spin = makeValueSpin(m_character.skill(i), group);
        layout->addWidget(button, row, 0);
        layout->addWidget(spin, row, 1);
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
    return group;
}

void CharacterSheetWindow::buildSkills()
{
    // Heights in rows: 1 for the title, 1 per skill, 1 per existing sub-skill.
    std::vector<int> heights;
    for (const auto &category : kSkillCategories) {
        int h = 1;
        for (std::size_t i = 0; i < kSkillCount; ++i)
            if (kSkills[i].category == category.category)
                h += 1 + static_cast<int>(m_character.subSkills(i).size());
        heights.push_back(h);
    }
    const std::vector<int> columnOf = splitIntoColumns(heights, kSkillColumns);

    std::array<QVBoxLayout *, kSkillColumns> columns{};
    for (auto &column : columns) {
        column = new QVBoxLayout;
        ui->skillsLayout->addLayout(column, 1);
    }
    for (std::size_t s = 0; s < kSkillCategories.size(); ++s)
        columns[static_cast<std::size_t>(columnOf[s])]->addWidget(
            buildSkillSection(kSkillCategories[s], ui->skillsContainer));
    for (auto *column : columns)
        column->addStretch(1);

    updateSkillsMinimumSize();
    // Any change of the content's minimum size (sub-skill added or removed, style
    // polish…) ends with a LayoutRequest on the container: recompute then.
    ui->skillsContainer->installEventFilter(this);
}

bool CharacterSheetWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::LayoutRequest) {
        if (watched == ui->skillsContainer)
            updateSkillsMinimumSize();
        else if (watched == ui->weaponsContainer)
            updateScrollMinimumSize(ui->weaponsScroll);
        else if (watched == ui->inventoryContainer)
            updateScrollMinimumSize(ui->inventoryScroll);
        else if (watched == ui->cyberwareContainer)
            updateScrollMinimumSize(ui->cyberwareScroll);
        else if (watched == ui->storiesContainer)
            updateScrollMinimumSize(ui->storiesScroll);
    }
    return QMainWindow::eventFilter(watched, event);
}

void CharacterSheetWindow::addSubSkillRow(std::size_t parentIndex, qsizetype pos)
{
    const SubSkill &sub = m_character.subSkills(parentIndex).at(pos);
    QWidget *container = m_subContainers[parentIndex];

    auto *row = new QWidget(container);
    row->setObjectName(u"subSkillRow"_s);
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addSpacing(2 * row->fontMetrics().horizontalAdvance(u'M'));

    auto *name = new QLineEdit(sub.name, row);
    name->setObjectName(u"subSkillName"_s);
    name->setPlaceholderText(u"Nom…"_s);
    name->setMinimumWidth(charsWidth(name, 8));

    auto *remove = new QToolButton(row);
    remove->setObjectName(u"subSkillRemove"_s);
    remove->setText(u"−"_s);
    remove->setToolTip(u"Supprimer la sous-compétence"_s);

    auto *level = makeValueSpin(sub.level, row);
    level->setObjectName(u"subSkillLevel"_s);

    auto *roll = new QToolButton(row);
    roll->setObjectName(u"subSkillRoll"_s);
    roll->setText(u"Jet"_s);
    roll->setToolTip(u"Lancer le dé"_s);

    layout->addWidget(name, 1);
    layout->addWidget(remove);
    layout->addWidget(level);
    layout->addWidget(roll);

    container->layout()->addWidget(row);
    m_subRows[parentIndex].append(row);
    row->show();

    connect(name, &QLineEdit::editingFinished, this, [this, parentIndex, row, name] {
        const qsizetype p = m_subRows[parentIndex].indexOf(row);
        if (p < 0 || m_character.subSkills(parentIndex).at(p).name == name->text())
            return;
        m_character.setSubSkillName(parentIndex, p, name->text());
        save();
    });
    connect(level, &QSpinBox::valueChanged, this, [this, parentIndex, row](int v) {
        const qsizetype p = m_subRows[parentIndex].indexOf(row);
        if (p < 0)
            return;
        m_character.setSubSkillLevel(parentIndex, p, v);
        save();
    });
    connect(roll, &QToolButton::clicked, this, [this, parentIndex, row, name] {
        const qsizetype p = m_subRows[parentIndex].indexOf(row);
        if (p < 0)
            return;
        m_character.setSubSkillName(parentIndex, p, name->text());
        const SubSkill &s = m_character.subSkills(parentIndex).at(p);
        const Stat stat = kSkills[parentIndex].stat;
        showRoll(RollFormatter::subSkill(parentIndex, s.name, m_character.stat(stat), s.level,
                                         m_roller.roll()));
    });
    connect(remove, &QToolButton::clicked, this, [this, parentIndex, row] {
        removeSubSkillRow(parentIndex, row);
    });
}

void CharacterSheetWindow::removeSubSkillRow(std::size_t parentIndex, QWidget *row)
{
    const qsizetype pos = m_subRows[parentIndex].indexOf(row);
    if (pos < 0)
        return;
    // The name field may hold text not committed yet (the "−" button does not take focus).
    const QString name = row->findChild<QLineEdit *>(u"subSkillName"_s)->text();
    m_character.setSubSkillName(parentIndex, pos, name);
    const SubSkill sub = m_character.subSkills(parentIndex).at(pos);
    if (!sub.isEmpty()) {
        const QString question = u"Supprimer la sous-compétence %1 ?"_s
                                     .arg(RollFormatter::subSkillDisplayName(parentIndex, sub.name));
        if (!m_confirm || !m_confirm(question))
            return;
    }

    m_character.removeSubSkill(parentIndex, pos);
    m_subRows[parentIndex].removeAt(pos);
    // We are inside the clicked() of a child of `row`: defer the deletion.
    // Until then, the row's signals find no position anymore and are ignored.
    m_subContainers[parentIndex]->layout()->removeWidget(row);
    row->hide();
    row->deleteLater();
    m_subContainers[parentIndex]->setVisible(!m_subRows[parentIndex].isEmpty());
    updateSkillsMinimumSize();
    save();
}

void CharacterSheetWindow::updateSkillsMinimumSize()
{
    updateScrollMinimumSize(ui->skillsScroll);
}

void CharacterSheetWindow::updateScrollMinimumSize(QScrollArea *scroll)
{
    // The tab widget takes the largest minimum width of its pages: switching tabs
    // never resizes the window and both contents fit without horizontal scrolling.
    const int frame = 2 * scroll->frameWidth();
    const int scrollBar = style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, scroll);
    const int contentWidth = scroll->widget()->minimumSizeHint().width();
    scroll->setMinimumWidth(contentWidth + scrollBar + frame);

    const int spacing = scroll->widget()->layout() ? scroll->widget()->layout()->spacing() : 0;
    const int rowHeight = ArrowSpinBox().sizeHint().height() + std::max(0, spacing);
    scroll->setMinimumHeight(kMinVisibleSkillRows * rowHeight + frame);
}

// ---------------------------------------------------------------------------
// Weapons tab
// ---------------------------------------------------------------------------

void CharacterSheetWindow::buildWeapons()
{
    QWidget *container = ui->weaponsContainer;

    // Add bar: weapon list grouped by category (titles not selectable), then "+".
    auto *bar = new QHBoxLayout;
    m_weaponTypeCombo = new QComboBox(container);
    m_weaponTypeCombo->setObjectName(u"weaponTypeCombo"_s);
    m_wheelGuard->protect(m_weaponTypeCombo);
    auto *model = qobject_cast<QStandardItemModel *>(m_weaponTypeCombo->model());
    int firstSelectable = -1;
    for (const WeaponCategory category : {WeaponCategory::Melee, WeaponCategory::Ranged}) {
        auto *title = new QStandardItem(category == WeaponCategory::Melee ? u"Mêlée"_s : u"Distance"_s);
        title->setFlags(title->flags() & ~(Qt::ItemIsEnabled | Qt::ItemIsSelectable));
        QFont font = m_weaponTypeCombo->font();
        font.setBold(true);
        title->setFont(font);
        model->appendRow(title);
        for (const WeaponInfo &info : kWeapons) {
            if (info.category != category)
                continue;
            m_weaponTypeCombo->addItem(info.nameFr.toString(), info.key.toString());
            if (firstSelectable < 0)
                firstSelectable = m_weaponTypeCombo->count() - 1;
        }
    }
    m_weaponTypeCombo->setCurrentIndex(firstSelectable);

    auto *add = new QToolButton(container);
    add->setObjectName(u"addWeapon"_s);
    add->setText(u"Ajouter l'arme sélectionnée"_s);
    add->setToolTip(u"Ajouter l'arme sélectionnée"_s);
    bar->addWidget(m_weaponTypeCombo);
    bar->addWidget(add);
    bar->addStretch(1);
    ui->weaponsLayout->addLayout(bar);
    connect(add, &QToolButton::clicked, this, &CharacterSheetWindow::addSelectedWeapon);

    // One section per category.
    const std::array<QString, 2> titles{u"Armes de mêlée"_s, u"Armes à distance"_s};
    const std::array<QString, 2> names{u"meleeWeapons"_s, u"rangedWeapons"_s};
    for (std::size_t i = 0; i < m_weaponGroups.size(); ++i) {
        auto *group = new QGroupBox(titles[i], container);
        group->setObjectName(names[i]);
        new QVBoxLayout(group);
        m_weaponGroups[i] = group;
        ui->weaponsLayout->addWidget(group);
    }
    ui->weaponsLayout->addStretch(1);

    m_weaponRows.resize(m_character.weapons().size());
    rebuildWeaponSections();
    updateScrollMinimumSize(ui->weaponsScroll);
    ui->weaponsContainer->installEventFilter(this);
}

void CharacterSheetWindow::rebuildWeaponSections()
{
    for (const WeaponCategory category : {WeaponCategory::Melee, WeaponCategory::Ranged}) {
        const std::size_t slot = categorySlot(category);
        QGroupBox *group = m_weaponGroups[slot];
        if (QWidget *old = m_weaponSections[slot]) {
            // We may be inside the clicked() of a child of `old`: defer the deletion.
            group->layout()->removeWidget(old);
            old->hide();
            old->deleteLater();
        }
        m_weaponSections[slot] = buildWeaponSection(category, group);
        group->layout()->addWidget(m_weaponSections[slot]);
        m_weaponSections[slot]->show();
    }
    for (qsizetype pos = 0; pos < m_weaponRows.size(); ++pos)
        refreshWeaponRow(pos);
}

QWidget *CharacterSheetWindow::buildWeaponSection(WeaponCategory category, QWidget *parent)
{
    auto *section = new QWidget(parent);
    auto *grid = new QGridLayout(section);
    grid->setContentsMargins(0, 0, 0, 0);

    QList<qsizetype> positions;
    for (qsizetype pos = 0; pos < m_character.weapons().size(); ++pos)
        if (weaponInfo(m_character.weaponIndex(pos)).category == category)
            positions.append(pos);

    if (positions.isEmpty()) {
        auto *empty = new QLabel(u"Aucune arme"_s, section);
        empty->setObjectName(u"noWeapon"_s);
        empty->setForegroundRole(QPalette::PlaceholderText);
        grid->addWidget(empty, 0, 0);
        return section;
    }

    QStringList headers{u"Nom"_s, u"Mains"_s, u"Dégâts"_s, u"Attaques/round"_s, u"Dissimulable"_s};
    if (category == WeaponCategory::Ranged)
        headers << u"Munitions"_s << u"Max"_s << QString() << u"Mode"_s;
    for (qsizetype c = 0; c < headers.size(); ++c)
        if (!headers[c].isEmpty())
            grid->addWidget(new QLabel(headers[c], section), 0, static_cast<int>(c));
    grid->setColumnStretch(0, 1);

    int row = 1;
    for (const qsizetype pos : positions)
        addWeaponRow(grid, row++, pos, section);
    return section;
}

void CharacterSheetWindow::addWeaponRow(QGridLayout *grid, int row, qsizetype pos, QWidget *parent)
{
    const std::size_t w = m_character.weaponIndex(pos);
    const WeaponInfo &info = weaponInfo(w);
    WeaponRow &state = m_weaponRows[pos];
    int col = 0;

    auto *name = makeReadOnlyField(info.nameFr.toString(), u"weaponName"_s, info.nameFr.toString(), parent);
    name->setToolTip(weaponTooltip(w));
    grid->addWidget(name, row, col++);
    const std::array<std::pair<QString, QString>, 4> fixed{{
        {QString::number(info.hands), u"weaponHands"_s},
        {u"%1d6"_s.arg(info.damageDice), u"weaponDamage"_s},
        {QString::number(info.rof), u"weaponRof"_s},
        {info.concealable ? u"Oui"_s : u"Non"_s, u"weaponConceal"_s},
    }};
    for (const auto &[text, objectName] : fixed) {
        auto *field = makeReadOnlyField(text, objectName, text, parent);
        field->setAlignment(Qt::AlignCenter);
        grid->addWidget(field, row, col++);
    }

    state.ammo = nullptr;
    state.reload = nullptr;
    state.modeCombo = nullptr;
    if (info.category == WeaponCategory::Ranged) {
        const bool magazine = info.magazine > 0;
        const QString max = magazine ? QString::number(info.magazine) : kNoAmmo;
        state.ammo = makeReadOnlyField(max, u"weaponAmmo"_s, max, parent);
        state.ammo->setAlignment(Qt::AlignCenter);
        auto *maxField = makeReadOnlyField(max, u"weaponAmmoMax"_s, max, parent);
        maxField->setAlignment(Qt::AlignCenter);
        grid->addWidget(state.ammo, row, col++);
        grid->addWidget(maxField, row, col++);

        if (magazine) {
            state.reload = new QPushButton(u"Recharger"_s, parent);
            state.reload->setObjectName(u"weaponReload"_s);
            state.reload->setToolTip(u"Remettre le chargeur au maximum"_s);
            grid->addWidget(state.reload, row, col);
            connect(state.reload, &QPushButton::clicked, this, [this, pos] {
                m_character.reloadWeapon(pos);
                refreshWeaponRow(pos);
                save();
            });
        }
        ++col; // empty cell for the bow, to keep the columns aligned

        const QList<WeaponMode> modes = availableModes(w);
        if (modes.size() > 1) {
            state.modeCombo = new QComboBox(parent);
            state.modeCombo->setObjectName(u"weaponMode"_s);
            for (const WeaponMode mode : modes)
                state.modeCombo->addItem(weaponModeName(mode).toString(), static_cast<int>(mode));
            state.modeCombo->setCurrentIndex(std::max(0, static_cast<int>(modes.indexOf(state.mode))));
            m_wheelGuard->protect(state.modeCombo);
            grid->addWidget(state.modeCombo, row, col);
            connect(state.modeCombo, &QComboBox::currentIndexChanged, this, [this, pos, modes](int index) {
                if (index < 0 || pos >= m_weaponRows.size())
                    return;
                m_weaponRows[pos].mode = modes[index];
                refreshWeaponRow(pos);
            });
        }
        ++col;
    }

    state.aim = new QCheckBox(u"Viser"_s, parent);
    state.aim->setObjectName(u"weaponAim"_s);
    state.aim->setToolTip(u"Tir visé : -%1 à l'attaque"_s.arg(WeaponAttack::kAimPenalty));
    state.aim->setChecked(state.aimed);
    grid->addWidget(state.aim, row, col++);
    connect(state.aim, &QCheckBox::toggled, this, [this, pos](bool checked) {
        if (pos < m_weaponRows.size())
            m_weaponRows[pos].aimed = checked;
    });

    state.attack = new QPushButton(u"Attaquer"_s, parent);
    state.attack->setObjectName(u"weaponAttack"_s);
    grid->addWidget(state.attack, row, col++);
    connect(state.attack, &QPushButton::clicked, this, [this, pos] { attackWithWeapon(pos); });

    state.damage = new QPushButton(u"Dégâts"_s, parent);
    state.damage->setObjectName(u"weaponDamageRoll"_s);
    grid->addWidget(state.damage, row, col++);
    connect(state.damage, &QPushButton::clicked, this, [this, pos] { rollWeaponDamage(pos); });

    auto *remove = new QToolButton(parent);
    remove->setObjectName(u"weaponRemove"_s);
    remove->setText(u"−"_s);
    remove->setToolTip(u"Supprimer l'arme"_s);
    grid->addWidget(remove, row, col++);
    connect(remove, &QToolButton::clicked, this, [this, pos] { removeWeapon(pos); });
}

void CharacterSheetWindow::refreshWeaponRow(qsizetype pos)
{
    if (pos < 0 || pos >= m_weaponRows.size())
        return;
    WeaponRow &state = m_weaponRows[pos];
    const WeaponInfo &info = weaponInfo(m_character.weaponIndex(pos));
    const int ammo = m_character.weapons().at(pos).ammo;

    if (state.ammo)
        state.ammo->setText(info.magazine > 0 ? QString::number(ammo) : kNoAmmo);
    if (state.reload)
        state.reload->setEnabled(ammo < info.magazine);
    if (state.attack) {
        const bool enough = WeaponAttack::hasEnoughAmmo(info, ammo, state.mode);
        state.attack->setEnabled(enough);
        state.attack->setToolTip(enough ? u"Lancer l'attaque"_s : u"Munitions insuffisantes — rechargez"_s);
    }
    if (state.aim) {
        const bool canAim = WeaponAttack::canAim(state.mode);
        if (!canAim)
            state.aim->setChecked(false); // also clears state.aimed
        state.aim->setEnabled(canAim);
    }
    if (state.damage) {
        const bool deals = WeaponAttack::dealsDamage(state.mode);
        state.damage->setEnabled(deals);
        state.damage->setToolTip(deals ? u"Lancer les dés de dégâts"_s
                                       : u"Le tir de suppression n'inflige pas de dégâts"_s);
    }
}

void CharacterSheetWindow::addSelectedWeapon()
{
    if (m_character.addWeapon(m_weaponTypeCombo->currentData().toString()) < 0)
        return;
    m_weaponRows.append(WeaponRow{});
    rebuildWeaponSections();
    save();
}

void CharacterSheetWindow::removeWeapon(qsizetype pos)
{
    if (pos < 0 || pos >= m_weaponRows.size())
        return;
    const WeaponInfo &info = weaponInfo(m_character.weaponIndex(pos));
    if (!m_confirm || !m_confirm(u"Supprimer l'arme %1 ?"_s.arg(info.nameFr)))
        return;
    m_character.removeWeapon(pos);
    m_weaponRows.removeAt(pos);
    rebuildWeaponSections();
    save();
}

void CharacterSheetWindow::attackWithWeapon(qsizetype pos)
{
    if (pos < 0 || pos >= m_weaponRows.size())
        return;
    const std::size_t w = m_character.weaponIndex(pos);
    const WeaponInfo &info = weaponInfo(w);
    const WeaponMode mode = m_weaponRows[pos].mode;
    const bool aimed = m_weaponRows[pos].aimed;
    // Ammunition is spent before the result is shown.
    const bool spent = m_character.consumeAmmo(pos, WeaponAttack::ammoCost(mode));
    refreshWeaponRow(pos);
    if (!spent)
        return;
    if (info.magazine > 0)
        save();
    const std::size_t skill = WeaponAttack::attackSkillIndex(w, mode);
    showRoll(RollFormatter::weaponAttack(w, mode, m_character.stat(info.stat), m_character.skill(skill),
                                         m_roller.roll(), aimed));
}

void CharacterSheetWindow::rollWeaponDamage(qsizetype pos)
{
    if (pos < 0 || pos >= m_weaponRows.size())
        return;
    const std::size_t w = m_character.weaponIndex(pos);
    const WeaponMode mode = m_weaponRows[pos].mode;
    if (!WeaponAttack::dealsDamage(mode))
        return;
    const int count = WeaponAttack::damageDiceCount(weaponInfo(w), mode);
    showRoll(RollFormatter::weaponDamage(w, mode, m_roller.rollD6(count)));
}

// ---------------------------------------------------------------------------
// Inventory tab
// ---------------------------------------------------------------------------

void CharacterSheetWindow::buildInventory()
{
    QWidget *container = ui->inventoryContainer;

    auto *bar = new QHBoxLayout;
    auto *add = new QToolButton(container);
    add->setObjectName(u"addItem"_s);
    add->setText(u"Ajouter un objet dans l'inventaire"_s);
    add->setToolTip(u"Ajouter un objet"_s);
    bar->addWidget(add);
    bar->addStretch(1);
    ui->inventoryLayout->addLayout(bar);
    connect(add, &QToolButton::clicked, this, &CharacterSheetWindow::addInventoryItem);

    m_inventoryGroup = new QGroupBox(u"Objets"_s, container);
    m_inventoryGroup->setObjectName(u"inventoryItems"_s);
    new QVBoxLayout(m_inventoryGroup);
    ui->inventoryLayout->addWidget(m_inventoryGroup);
    ui->inventoryLayout->addStretch(1);

    // Money, at the bottom of the page.
    auto *finances = new QGroupBox(u"Finances"_s, container);
    finances->setObjectName(u"finances"_s);
    auto *form = new QFormLayout(finances);
    form->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
    const auto makeMoneySpin = [this, finances](int value, const QString &objectName) {
        auto *spin = new ArrowSpinBox(finances);
        spin->setObjectName(objectName);
        spin->setRange(0, Character::kMaxMoney);
        spin->setSuffix(u" ED"_s);
        spin->setGroupSeparatorShown(true);
        spin->setValue(value);
        m_wheelGuard->protect(spin);
        return spin;
    };
    auto *eddies = makeMoneySpin(m_character.eddies(), u"eddiesSpin"_s);
    eddies->setToolTip(u"Argent disponible, en Eurodollars (aussi appelé ED ou eddies)"_s);
    auto *rent = makeMoneySpin(m_character.rent(), u"rentSpin"_s);
    rent->setToolTip(u"Montant à payer chaque mois"_s);
    form->addRow(u"Eddies :"_s, eddies);
    form->addRow(u"Loyer mensuel :"_s, rent);
    ui->inventoryLayout->addWidget(finances);
    connect(eddies, &QSpinBox::valueChanged, this, [this](int v) {
        m_character.setEddies(v);
        save();
    });
    connect(rent, &QSpinBox::valueChanged, this, [this](int v) {
        m_character.setRent(v);
        save();
    });

    rebuildInventorySection();
    updateScrollMinimumSize(ui->inventoryScroll);
    ui->inventoryContainer->installEventFilter(this);
}

void CharacterSheetWindow::rebuildInventorySection()
{
    if (QWidget *old = m_inventorySection) {
        // We may be inside the clicked() of a child of `old`: defer the deletion.
        m_inventoryGroup->layout()->removeWidget(old);
        old->hide();
        old->deleteLater();
    }

    auto *section = new QWidget(m_inventoryGroup);
    m_inventorySection = section;
    auto *grid = new QGridLayout(section);
    grid->setContentsMargins(0, 0, 0, 0);
    m_inventoryGroup->layout()->addWidget(section);

    const QList<InventoryItem> &items = m_character.inventory();
    if (items.isEmpty()) {
        auto *empty = new QLabel(u"Aucun objet"_s, section);
        empty->setObjectName(u"noItem"_s);
        empty->setForegroundRole(QPalette::PlaceholderText);
        grid->addWidget(empty, 0, 0);
        section->show();
        return;
    }

    grid->addWidget(new QLabel(u"Titre"_s, section), 0, 1);
    grid->addWidget(new QLabel(u"Description"_s, section), 0, 2);
    grid->setColumnStretch(2, 1);

    const auto makeCell = [section](const QString &text, const QString &objectName) {
        auto *label = new QLabel(text, section);
        label->setObjectName(objectName);
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
        label->setFrameShape(QFrame::StyledPanel);
        label->setAlignment(Qt::AlignLeft | Qt::AlignTop);
        label->setTextInteractionFlags(Qt::TextSelectableByMouse);
        return label;
    };

    for (qsizetype pos = 0; pos < items.size(); ++pos) {
        const int row = static_cast<int>(pos) + 1;

        auto *remove = new QToolButton(section);
        remove->setObjectName(u"itemRemove"_s);
        remove->setText(u"−"_s);
        remove->setToolTip(u"Supprimer l'objet"_s);
        grid->addWidget(remove, row, 0, Qt::AlignTop);
        connect(remove, &QToolButton::clicked, this, [this, pos] { removeInventoryItem(pos); });

        // Explicit minimum widths: long texts wrap instead of widening the window.
        auto *title = makeCell(items[pos].title, u"itemTitle"_s);
        title->setMinimumWidth(charsWidth(title, 12));
        title->setMaximumWidth(charsWidth(title, 30));
        grid->addWidget(title, row, 1);

        auto *description = makeCell(items[pos].description, u"itemDescription"_s);
        description->setMinimumWidth(charsWidth(description, 20));
        grid->addWidget(description, row, 2);
    }
    section->show();
}

void CharacterSheetWindow::addInventoryItem()
{
    if (!m_editItem)
        return;
    const std::optional<InventoryItem> item = m_editItem();
    if (!item)
        return;
    m_character.addItem(item->title, item->description);
    rebuildInventorySection();
    save();
}

void CharacterSheetWindow::removeInventoryItem(qsizetype pos)
{
    if (pos < 0 || pos >= m_character.inventory().size())
        return;
    const QString title = m_character.inventory().at(pos).title;
    if (!m_confirm || !m_confirm(u"Supprimer l'objet %1 ?"_s.arg(title)))
        return;
    m_character.removeItem(pos);
    rebuildInventorySection();
    save();
}

// ---------------------------------------------------------------------------
// Cyberware tab
// ---------------------------------------------------------------------------

void CharacterSheetWindow::buildCyberware()
{
    constexpr int kColumns = 3;
    QWidget *container = ui->cyberwareContainer;

    m_humanityTotal = new QLabel(container);
    m_humanityTotal->setObjectName(u"humanityTotal"_s);
    QFont bold = m_humanityTotal->font();
    bold.setBold(true);
    m_humanityTotal->setFont(bold);
    ui->cyberwareLayout->addWidget(m_humanityTotal);

    auto *grid = new QGridLayout;
    for (int c = 0; c < kColumns; ++c)
        grid->setColumnStretch(c, 1);
    for (std::size_t i = 0; i < kCyberSectionCount; ++i) {
        const CyberSectionInfo &info = kCyberSections[i];
        CyberSectionWidgets &w = m_cyberSections[i];

        w.group = new QGroupBox(container);
        w.group->setObjectName(u"cyber_%1"_s.arg(info.key));
        auto *layout = new QVBoxLayout(w.group);

        auto *header = new QHBoxLayout;
        w.active = new QCheckBox(info.nameFr.toString(), w.group);
        w.active->setObjectName(u"cyberActive"_s);
        w.active->setFont(bold);
        w.active->setChecked(m_character.cyberSectionActive(i));
        w.count = new QLabel(w.group);
        w.count->setObjectName(u"cyberCount"_s);
        w.add = new QToolButton(w.group);
        w.add->setObjectName(u"addImplant"_s);
        w.add->setText(u"+"_s);
        header->addWidget(w.active);
        header->addStretch(1);
        header->addWidget(w.count);
        header->addWidget(w.add);
        layout->addLayout(header);

        connect(w.active, &QCheckBox::toggled, this, [this, i](bool checked) {
            if (!m_character.setCyberSectionActive(i, checked)) {
                // Refused: the section still holds implants.
                const QSignalBlocker block(m_cyberSections[i].active);
                m_cyberSections[i].active->setChecked(true);
                return;
            }
            rebuildCyberSection(i);
            save();
        });
        connect(w.add, &QToolButton::clicked, this, [this, i] { addImplant(i); });

        const int index = static_cast<int>(i);
        grid->addWidget(w.group, index / kColumns, index % kColumns, Qt::AlignTop);
        rebuildCyberSection(i);
    }
    ui->cyberwareLayout->addLayout(grid);
    ui->cyberwareLayout->addStretch(1);

    updateHumanityTotal();
    updateScrollMinimumSize(ui->cyberwareScroll);
    ui->cyberwareContainer->installEventFilter(this);
}

void CharacterSheetWindow::rebuildCyberSection(std::size_t section)
{
    const CyberSectionInfo &info = kCyberSections[section];
    CyberSectionWidgets &w = m_cyberSections[section];
    const QList<Implant> &implants = m_character.implants(section);
    const bool active = m_character.cyberSectionActive(section);
    const bool full = implants.size() >= info.slotCount;

    // The base piece cannot be removed while it holds implants.
    w.active->setEnabled(implants.isEmpty());
    w.active->setToolTip(implants.isEmpty() ? u"Installer ou retirer la pièce mère"_s
                                            : u"Retirez d'abord les implants de cette section"_s);
    w.count->setText(u"%1/%2"_s.arg(implants.size()).arg(info.slotCount));
    w.add->setEnabled(active && !full);
    w.add->setToolTip(!active ? u"Installez d'abord la pièce mère"_s
                      : full  ? u"Tous les emplacements sont occupés"_s
                              : u"Ajouter un implant"_s);

    if (QWidget *old = w.slotList) {
        // We may be inside the clicked() of a child of `old`: defer the deletion.
        w.group->layout()->removeWidget(old);
        old->hide();
        old->deleteLater();
    }
    auto *slotList = new QWidget(w.group);
    w.slotList = slotList;
    auto *grid = new QGridLayout(slotList);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setColumnStretch(1, 1);

    int row = 0;
    for (qsizetype pos = 0; pos < implants.size(); ++pos) {
        const Implant &implant = implants[pos];
        auto *remove = new QToolButton(slotList);
        remove->setObjectName(u"implantRemove"_s);
        remove->setText(u"−"_s);
        remove->setToolTip(u"Retirer l'implant"_s);
        grid->addWidget(remove, row, 0, Qt::AlignTop);
        connect(remove, &QToolButton::clicked, this, [this, section, pos] { removeImplant(section, pos); });

        auto *name = new QLabel(implant.name, slotList);
        name->setObjectName(u"implantName"_s);
        name->setTextFormat(Qt::PlainText);
        name->setWordWrap(true);
        name->setMinimumWidth(charsWidth(name, 10));
        grid->addWidget(name, row, 1);

        auto *loss = new QLabel(u"−%1 HUM"_s.arg(implant.humanityLoss), slotList);
        loss->setObjectName(u"implantHumanityLoss"_s);
        loss->setToolTip(u"Perte d'humanité"_s);
        grid->addWidget(loss, row, 2, Qt::AlignTop | Qt::AlignRight);
        ++row;

        if (!implant.description.isEmpty()) {
            auto *description = new QLabel(implant.description, slotList);
            description->setObjectName(u"implantDescription"_s);
            description->setTextFormat(Qt::PlainText);
            description->setWordWrap(true);
            description->setMinimumWidth(charsWidth(description, 10));
            description->setForegroundRole(QPalette::PlaceholderText);
            description->setTextInteractionFlags(Qt::TextSelectableByMouse);
            grid->addWidget(description, row, 1, 1, 2);
            ++row;
        }
    }
    for (qsizetype slot = implants.size(); slot < info.slotCount; ++slot) {
        auto *label = new QLabel(u"Emplacement libre"_s, slotList);
        label->setObjectName(u"freeSlot"_s);
        label->setForegroundRole(QPalette::PlaceholderText);
        grid->addWidget(label, row++, 1, 1, 2);
    }
    // Without its base piece, the slots are shown greyed out.
    slotList->setEnabled(active);
    w.group->layout()->addWidget(slotList);
    slotList->show();
}

void CharacterSheetWindow::updateHumanityTotal()
{
    m_humanityTotal->setText(u"Perte d'humanité totale : %1"_s.arg(m_character.totalHumanityLoss()));
}

void CharacterSheetWindow::addImplant(std::size_t section)
{
    if (!m_editImplant || !m_character.cyberSectionActive(section)
        || m_character.implants(section).size() >= kCyberSections[section].slotCount)
        return;
    const std::optional<Implant> implant = m_editImplant(section);
    if (!implant)
        return;
    if (m_character.addImplant(section, implant->name, implant->humanityLoss, implant->description) < 0)
        return;
    rebuildCyberSection(section);
    updateHumanityTotal();
    save();
}

void CharacterSheetWindow::removeImplant(std::size_t section, qsizetype pos)
{
    if (pos < 0 || pos >= m_character.implants(section).size())
        return;
    const QString question = u"Retirer l'implant %1 de %2 ?"_s.arg(m_character.implants(section).at(pos).name,
                                                                     kCyberSections[section].nameFr);
    if (!m_confirm || !m_confirm(question))
        return;
    m_character.removeImplant(section, pos);
    rebuildCyberSection(section);
    updateHumanityTotal();
    save();
}

// ---------------------------------------------------------------------------
// Stories tab
// ---------------------------------------------------------------------------

void CharacterSheetWindow::buildStories()
{
    QWidget *container = ui->storiesContainer;

    auto *bar = new QHBoxLayout;
    auto *add = new QPushButton(u"Ajouter une histoire"_s, container);
    add->setObjectName(u"addStory"_s);
    bar->addWidget(add);
    bar->addStretch(1);
    ui->storiesLayout->addLayout(bar);
    connect(add, &QPushButton::clicked, this, &CharacterSheetWindow::addStory);

    m_storiesList = new QWidget(container);
    m_storiesList->setObjectName(u"storiesList"_s);
    auto *listLayout = new QVBoxLayout(m_storiesList);
    listLayout->setContentsMargins(0, 0, 0, 0);
    ui->storiesLayout->addWidget(m_storiesList);
    ui->storiesLayout->addStretch(1);

    m_storyCollapsed.fill(false, m_character.stories().size());
    rebuildStories();
    updateScrollMinimumSize(ui->storiesScroll);
    ui->storiesContainer->installEventFilter(this);
}

void CharacterSheetWindow::rebuildStories()
{
    if (QWidget *old = m_storiesSection) {
        // We may be inside the clicked() of a child of `old`: defer the deletion.
        m_storiesList->layout()->removeWidget(old);
        old->hide();
        old->deleteLater();
    }
    m_storyWidgets.clear();

    auto *section = new QWidget(m_storiesList);
    m_storiesSection = section;
    auto *layout = new QVBoxLayout(section);
    layout->setContentsMargins(0, 0, 0, 0);
    m_storiesList->layout()->addWidget(section);

    const QList<Story> &stories = m_character.stories();
    if (stories.isEmpty()) {
        auto *empty = new QLabel(u"Aucune histoire"_s, section);
        empty->setObjectName(u"noStory"_s);
        empty->setForegroundRole(QPalette::PlaceholderText);
        layout->addWidget(empty);
    }
    for (qsizetype pos = 0; pos < stories.size(); ++pos) {
        auto *story = new StoryWidget(stories[pos], section);
        story->setCollapsed(m_storyCollapsed.value(pos));
        layout->addWidget(story);
        m_storyWidgets.append(story);

        connect(story, &StoryWidget::titleEdited, this,
                [this, story](const QString &title) { editStoryTitle(story, title); });
        connect(story, &StoryWidget::descriptionEdited, this,
                [this, story](const QString &description) { editStoryDescription(story, description); });
        connect(story, &StoryWidget::removeRequested, this, [this, story] { removeStory(story); });
        connect(story, &StoryWidget::collapsedChanged, this, [this, story](bool collapsed) {
            if (const qsizetype p = m_storyWidgets.indexOf(story); p >= 0)
                m_storyCollapsed[p] = collapsed;
        });
    }
    section->show();
}

void CharacterSheetWindow::addStory()
{
    if (!m_editStory)
        return;
    const std::optional<Story> story = m_editStory();
    if (!story)
        return;
    if (m_character.hasStoryTitle(story->title)) {
        if (m_warn)
            m_warn(u"Titre déjà utilisé"_s,
                   u"Le titre « %1 » est déjà utilisé par une autre histoire."_s.arg(story->title.trimmed()));
        return;
    }
    if (m_character.addStory(story->title, story->description) < 0)
        return;
    m_storyCollapsed.append(false);
    rebuildStories();
    save();
}

void CharacterSheetWindow::removeStory(StoryWidget *widget)
{
    const qsizetype pos = m_storyWidgets.indexOf(widget);
    if (pos < 0)
        return;
    const QString title = m_character.stories().at(pos).title;
    if (!m_confirm || !m_confirm(u"Supprimer l'histoire %1 ?"_s.arg(title)))
        return;
    m_character.removeStory(pos);
    m_storyCollapsed.removeAt(pos);
    rebuildStories();
    save();
}

void CharacterSheetWindow::editStoryTitle(StoryWidget *widget, const QString &title)
{
    const qsizetype pos = m_storyWidgets.indexOf(widget);
    if (pos < 0)
        return;
    const QString previous = m_character.stories().at(pos).title;
    if (!m_character.setStoryTitle(pos, title)) {
        // Refused: show the previous title again.
        widget->setTitle(previous);
        if (!title.trimmed().isEmpty() && m_warn)
            m_warn(u"Titre déjà utilisé"_s,
                   u"Le titre « %1 » est déjà utilisé par une autre histoire."_s.arg(title.trimmed()));
        return;
    }
    widget->setTitle(m_character.stories().at(pos).title);
    save();
}

void CharacterSheetWindow::editStoryDescription(StoryWidget *widget, const QString &description)
{
    const qsizetype pos = m_storyWidgets.indexOf(widget);
    if (pos < 0)
        return;
    const bool accepted = m_character.setStoryDescription(pos, description);
    // Refused (empty) or cleaned up (trailing whitespace): show the stored text.
    widget->setDescription(m_character.stories().at(pos).description);
    if (accepted)
        save();
}

void CharacterSheetWindow::applyInitialSize()
{
    if (QLayout *l = layout())
        l->setSizeConstraint(QLayout::SetMinimumSize);
    ui->centralLayout->activate();
    if (QLayout *l = layout())
        l->activate();

    QSize size = minimumSizeHint().expandedTo(minimumSize());
    // Grow to show every skill without scrolling, if the screen allows it.
    const int frame = 2 * ui->skillsScroll->frameWidth();
    const int wanted = ui->skillsContainer->sizeHint().height() + frame;
    size.rheight() += std::max(0, wanted - ui->skillsScroll->minimumHeight());

    const QScreen *scr = screen() ? screen() : QGuiApplication::primaryScreen();
    if (scr) {
        const QRect avail = scr->availableGeometry();
        const int titleBar = style()->pixelMetric(QStyle::PM_TitleBarHeight);
        size = size.boundedTo(QSize(avail.width(), avail.height() - titleBar))
                   .expandedTo(minimumSize());
    }
    resize(size);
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
    emit nameChanged(m_character.name());
}

void CharacterSheetWindow::save()
{
    if (!m_repo.save(m_character))
        statusBar()->showMessage(u"Échec de l'enregistrement dans %1"_s.arg(m_repo.directory()), 5000);
}

void CharacterSheetWindow::showRoll(const RollText &roll)
{
    if (m_showRoll)
        m_showRoll(roll);
}

void CharacterSheetWindow::closeEvent(QCloseEvent *event)
{
    commitName();
    // Commit any sub-skill name still being typed.
    if (auto *edit = qobject_cast<QLineEdit *>(focusWidget()); edit && edit != ui->nameEdit)
        emit edit->editingFinished();
    // And any story title or description being edited.
    for (EditableLabel *label : findChildren<EditableLabel *>())
        label->commit();
    save();
    event->accept();
}
