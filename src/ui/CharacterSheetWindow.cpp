#include "ui/CharacterSheetWindow.h"
#include "ui_CharacterSheetWindow.h"

#include "core/CharacterRepository.h"
#include "core/ColumnSplit.h"
#include "core/RollFormatter.h"
#include "ui/WheelGuard.h"

#include <QCloseEvent>
#include <QGridLayout>
#include <QGroupBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QSpinBox>
#include <QStatusBar>
#include <QStyle>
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
        return QMessageBox::question(this, u"Supprimer la sous-compétence"_s, question,
                                     QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
               == QMessageBox::Yes;
    };

    for (const auto &role : kRoles)
        ui->roleCombo->addItem(role.nameFr.toString(), static_cast<int>(roleIndex(role.id)));
    m_wheelGuard->protect(ui->roleCombo);
    m_wheelGuard->protect(ui->rankSpin);

    loadHeader();
    setupHeaderSizes();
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

    applyInitialSize();
}

CharacterSheetWindow::~CharacterSheetWindow()
{
    // Children are destroyed by ~QWidget, after this destructor: a focused line
    // edit would then emit editingFinished into a half-destroyed window.
    ui->skillsContainer->removeEventFilter(this);
    for (QObject *child : findChildren<QObject *>())
        QObject::disconnect(child, nullptr, this, nullptr);
    delete ui;
}

QSpinBox *CharacterSheetWindow::makeValueSpin(int value, QWidget *parent)
{
    auto *spin = new QSpinBox(parent);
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

        auto *current = makeValueSpin(m_character.stat(stat), ui->statsGroup);
        current->setObjectName(u"stat_%1"_s.arg(info.code));
        connect(current, &QSpinBox::valueChanged, this, [this, stat](int v) {
            m_character.setStat(stat, v);
            save();
        });

        if (Character::hasInitialValue(stat)) {
            auto *initial = makeValueSpin(m_character.statInitial(stat), ui->statsGroup);
            initial->setObjectName(u"stat_%1_initial"_s.arg(info.code));
            connect(initial, &QSpinBox::valueChanged, this, [this, stat](int v) {
                m_character.setStatInitial(stat, v);
                save();
            });
            auto *pair = new QGridLayout;
            auto *currentLabel = new QLabel(u"Actuelle"_s, ui->statsGroup);
            auto *initialLabel = new QLabel(u"Initiale"_s, ui->statsGroup);
            currentLabel->setBuddy(current);
            initialLabel->setBuddy(initial);
            pair->addWidget(currentLabel, 0, 0);
            pair->addWidget(current, 0, 1);
            pair->addWidget(initialLabel, 1, 0);
            pair->addWidget(initial, 1, 1);
            pair->setColumnStretch(1, 1);
            cell->addLayout(pair);
            label->setBuddy(current);
        } else {
            label->setBuddy(current);
            cell->addStretch(1);
            cell->addWidget(current);
            cell->addStretch(1);
        }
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
    const int spinWidth = QSpinBox().sizeHint().width();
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
    if (watched == ui->skillsContainer && event->type() == QEvent::LayoutRequest)
        updateSkillsMinimumSize();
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
    QScrollArea *scroll = ui->skillsScroll;
    const int frame = 2 * scroll->frameWidth();
    const int scrollBar = style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, scroll);
    const int contentWidth = ui->skillsContainer->minimumSizeHint().width();
    scroll->setMinimumWidth(contentWidth + scrollBar + frame);

    const int rowHeight = QSpinBox().sizeHint().height() + ui->skillsLayout->spacing();
    scroll->setMinimumHeight(kMinVisibleSkillRows * rowHeight + frame);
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
    // Commit any sub-skill name still being typed.
    if (auto *edit = qobject_cast<QLineEdit *>(focusWidget()); edit && edit != ui->nameEdit)
        emit edit->editingFinished();
    save();
    event->accept();
    emit closed();
}
