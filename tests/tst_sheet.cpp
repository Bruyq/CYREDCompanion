#include "core/CharacterRepository.h"
#include "core/RollFormatter.h"
#include "ui/ArrowSpinBox.h"
#include "ui/CharacterSheetWindow.h"
#include "ui/ImplantDialog.h"
#include "ui/InventoryItemDialog.h"
#include "ui/EditableLabel.h"
#include "ui/StoryDialog.h"
#include "ui/StoryWidget.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QStandardItemModel>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTextEdit>
#include <QToolButton>
#include <QWheelEvent>

#include <memory>
#include <optional>

using namespace cyred;
using namespace Qt::StringLiterals;

namespace {
void sendWheel(QWidget *target, int angle)
{
    const QPointF local(target->width() / 2.0, target->height() / 2.0);
    QWheelEvent event(local, target->mapToGlobal(local), QPoint(), QPoint(0, angle), Qt::NoButton,
                      Qt::NoModifier, Qt::NoScrollPhase, false);
    QApplication::sendEvent(target, &event);
}

void flushDeletes()
{
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();
}

// Lets pending layouts run, scrolls `w` into view if it lives in a scroll
// area (QTest clicks at window coordinates), then clicks it.
void clickVisible(QWidget *w)
{
    QVERIFY(w);
    QCoreApplication::processEvents();
    for (QWidget *p = w->parentWidget(); p; p = p->parentWidget()) {
        if (auto *area = qobject_cast<QScrollArea *>(p)) {
            area->ensureWidgetVisible(w);
            break;
        }
    }
    QCoreApplication::processEvents();
    QTest::mouseClick(w, Qt::LeftButton);
    QCoreApplication::processEvents();
}
} // namespace

class TestSheet : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_tmp;
    std::unique_ptr<CharacterRepository> m_repo;
    std::unique_ptr<CharacterSheetWindow> m_window;
    int m_confirmCalls = 0;
    bool m_confirmAnswer = false;
    QString m_lastQuestion;
    QList<RollText> m_rolls;
    std::optional<InventoryItem> m_nextItem; // returned by the injected item editor
    int m_editorCalls = 0;
    std::optional<Implant> m_nextImplant; // returned by the injected implant editor
    QList<std::size_t> m_implantEditorSections;
    std::optional<Story> m_nextStory; // returned by the injected story editor
    int m_storyEditorCalls = 0;
    QStringList m_warnings;

    CharacterSheetWindow *window() { return m_window.get(); }

    // Widgets named `objectName` shown in the weapon section `section`.
    template<typename T>
    QList<T *> weaponWidgets(const QString &section, const QString &objectName)
    {
        QList<T *> result;
        auto *group = m_window->findChild<QWidget *>(section);
        if (!group)
            return result;
        for (T *w : group->findChildren<T *>(objectName))
            if (w->isVisibleTo(group))
                result.append(w);
        return result;
    }

    void addWeapon(const QString &key)
    {
        auto *tabs = m_window->findChild<QTabWidget *>(u"skillsTabs"_s);
        QVERIFY(tabs);
        tabs->setCurrentIndex(1);
        QCoreApplication::processEvents();
        auto *combo = m_window->findChild<QComboBox *>(u"weaponTypeCombo"_s);
        QVERIFY(combo);
        const int index = combo->findData(key);
        QVERIFY(index >= 0);
        combo->setCurrentIndex(index);
        clickVisible(m_window->findChild<QToolButton *>(u"addWeapon"_s));
        flushDeletes();
    }

    // Visible widgets named `objectName` in the inventory group.
    template<typename T>
    QList<T *> itemWidgets(const QString &objectName)
    {
        return weaponWidgets<T>(u"inventoryItems"_s, objectName);
    }

    void addItem(const QString &title, const QString &description)
    {
        auto *tabs = m_window->findChild<QTabWidget *>(u"skillsTabs"_s);
        QVERIFY(tabs);
        tabs->setCurrentIndex(2);
        QCoreApplication::processEvents();
        m_nextItem = InventoryItem{title, description};
        clickVisible(m_window->findChild<QToolButton *>(u"addItem"_s));
        flushDeletes();
    }

    QGroupBox *cyberGroup(const QString &key)
    {
        return m_window->findChild<QGroupBox *>(u"cyber_"_s + key);
    }

    // Widgets named `objectName` currently shown in the cyberware section `key`.
    template<typename T>
    QList<T *> cyberWidgets(const QString &key, const QString &objectName)
    {
        return weaponWidgets<T>(u"cyber_"_s + key, objectName);
    }

    void showCyberwareTab()
    {
        auto *tabs = m_window->findChild<QTabWidget *>(u"skillsTabs"_s);
        QVERIFY(tabs);
        tabs->setCurrentIndex(3);
        QCoreApplication::processEvents();
    }

    void addImplant(const QString &key, const Implant &implant)
    {
        showCyberwareTab();
        m_nextImplant = implant;
        clickVisible(cyberGroup(key)->findChild<QToolButton *>(u"addImplant"_s));
        flushDeletes();
    }

    QStringList itemTitles()
    {
        QStringList titles;
        for (QLabel *label : itemWidgets<QLabel>(u"itemTitle"_s))
            titles << label->text();
        return titles;
    }

    void showStoriesTab()
    {
        auto *tabs = m_window->findChild<QTabWidget *>(u"skillsTabs"_s);
        QVERIFY(tabs);
        tabs->setCurrentIndex(4);
        QCoreApplication::processEvents();
    }

    void addStory(const QString &title, const QString &description)
    {
        showStoriesTab();
        m_nextStory = Story{title, description};
        clickVisible(m_window->findChild<QPushButton *>(u"addStory"_s));
        flushDeletes();
    }

    // Story widgets currently shown, in display order.
    QList<StoryWidget *> stories()
    {
        return weaponWidgets<StoryWidget>(u"storiesList"_s, u"story"_s);
    }

    QStringList storyTitles()
    {
        QStringList titles;
        for (StoryWidget *story : stories())
            titles << story->titleEdit()->label()->text();
        return titles;
    }

    // Clicks the label of `field`, types `text` in its editor and validates.
    void editInPlace(EditableLabel *field, const QString &text)
    {
        QVERIFY(field);
        clickVisible(field->label());
        QVERIFY(field->isEditing());
        QVERIFY(field->editor()->isVisible());
        QVERIFY(!field->label()->isVisible());
        if (auto *line = qobject_cast<QLineEdit *>(field->editor())) {
            line->setText(text);
            QTest::keyClick(line, Qt::Key_Return);
        } else {
            auto *area = qobject_cast<QTextEdit *>(field->editor());
            QVERIFY(area);
            area->setPlainText(text);
            QTest::keyClick(area, Qt::Key_Return, Qt::ControlModifier);
        }
        QCoreApplication::processEvents();
        QVERIFY(!field->isEditing());
        QVERIFY(field->label()->isVisible());
    }

    QList<QWidget *> subRows(const QString &key)
    {
        auto *container = m_window->findChild<QWidget *>(u"subSkills_"_s + key);
        if (!container)
            return {};
        QList<QWidget *> rows;
        for (QWidget *row : container->findChildren<QWidget *>(u"subSkillRow"_s, Qt::FindDirectChildrenOnly))
            if (row->isVisible())
                rows.append(row);
        return rows;
    }

private slots:
    void init()
    {
        m_tmp = std::make_unique<QTemporaryDir>();
        QVERIFY(m_tmp->isValid());
        m_repo = std::make_unique<CharacterRepository>(m_tmp->filePath(u"characters"_s));
        auto created = m_repo->create(u"Johnny"_s);
        QVERIFY(created);
        created->setStat(Stat::INT, 5);
        m_window = std::make_unique<CharacterSheetWindow>(*m_repo, *created);
        m_confirmCalls = 0;
        m_confirmAnswer = false;
        m_lastQuestion.clear();
        m_rolls.clear();
        m_window->setConfirmHandler([this](const QString &question) {
            ++m_confirmCalls;
            m_lastQuestion = question;
            return m_confirmAnswer;
        });
        m_window->setRollHandler([this](const RollText &roll) { m_rolls.append(roll); });
        m_nextItem.reset();
        m_editorCalls = 0;
        m_window->setItemEditor([this] {
            ++m_editorCalls;
            return m_nextItem;
        });
        m_nextImplant.reset();
        m_implantEditorSections.clear();
        m_window->setImplantEditor([this](std::size_t section) {
            m_implantEditorSections.append(section);
            return m_nextImplant;
        });
        m_nextStory.reset();
        m_storyEditorCalls = 0;
        m_warnings.clear();
        m_window->setStoryEditor([this] {
            ++m_storyEditorCalls;
            return m_nextStory;
        });
        m_window->setWarningHandler([this](const QString &, const QString &text) { m_warnings << text; });
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    }

    void cleanup()
    {
        m_window.reset();
        m_repo.reset();
        m_tmp.reset();
    }

    void layoutOrder()
    {
        auto *header = window()->findChild<QGroupBox *>(u"headerGroup"_s);
        auto *stats = window()->findChild<QGroupBox *>(u"statsGroup"_s);
        auto *tabs = window()->findChild<QTabWidget *>(u"skillsTabs"_s);
        QVERIFY(header && stats && tabs);
        QVERIFY(header->geometry().bottom() < stats->geometry().top());
        QVERIFY(stats->geometry().bottom() < tabs->geometry().top());
        // Skills first, then weapons; skills shown at opening.
        QCOMPARE(tabs->count(), 5);
        QCOMPARE(tabs->tabText(0), u"Compétences"_s);
        QCOMPARE(tabs->tabText(1), u"Armes"_s);
        QCOMPARE(tabs->tabText(2), u"Inventaire"_s);
        QCOMPARE(tabs->tabText(3), u"Cybermatériel"_s);
        QCOMPARE(tabs->tabText(4), u"Histoires"_s);
        QCOMPARE(tabs->currentIndex(), 0);
        QVERIFY(tabs->widget(0)->isAncestorOf(window()->findChild<QScrollArea *>(u"skillsScroll"_s)));
        QVERIFY(tabs->widget(1)->isAncestorOf(window()->findChild<QScrollArea *>(u"weaponsScroll"_s)));
        QVERIFY(tabs->widget(2)->isAncestorOf(window()->findChild<QScrollArea *>(u"inventoryScroll"_s)));
        QVERIFY(tabs->widget(3)->isAncestorOf(window()->findChild<QScrollArea *>(u"cyberwareScroll"_s)));
        QVERIFY(tabs->widget(4)->isAncestorOf(window()->findChild<QScrollArea *>(u"storiesScroll"_s)));

        // Stats grid 2 x 5: INT..COOL on the first row, WILL..EMP on the second.
        auto *intSpin = window()->findChild<QSpinBox *>(u"stat_INT"_s);
        auto *coolSpin = window()->findChild<QSpinBox *>(u"stat_COOL"_s);
        auto *willSpin = window()->findChild<QSpinBox *>(u"stat_WILL"_s);
        QVERIFY(intSpin && coolSpin && willSpin);
        QVERIFY(intSpin->x() < coolSpin->x());
        QVERIFY(willSpin->y() > intSpin->y());
        QVERIFY(window()->findChild<QSpinBox *>(u"stat_LUCK_initial"_s));
        QVERIFY(window()->findChild<QSpinBox *>(u"stat_EMP_initial"_s));
        QVERIFY(!window()->findChild<QSpinBox *>(u"stat_REF_initial"_s));
    }

    void luckInitialIsSaved()
    {
        auto *current = window()->findChild<QSpinBox *>(u"stat_LUCK"_s);
        auto *initial = window()->findChild<QSpinBox *>(u"stat_LUCK_initial"_s);
        current->setValue(3);
        initial->setValue(6);
        const auto loaded = m_repo->load(window()->character().id());
        QCOMPARE(loaded->stat(Stat::LUCK), 3);
        QCOMPARE(loaded->statInitial(Stat::LUCK), 6);
    }

    void luckEmpArrowButtons()
    {
        for (const QString &code : {u"LUCK"_s, u"EMP"_s}) {
            for (const QString &name : {u"stat_"_s + code, u"stat_"_s + code + u"_initial"_s}) {
                auto *spin = window()->findChild<QSpinBox *>(name);
                auto *up = window()->findChild<QToolButton *>(name + u"_up"_s);
                auto *down = window()->findChild<QToolButton *>(name + u"_down"_s);
                QVERIFY(spin && up && down);
                QCOMPARE(spin->buttonSymbols(), QAbstractSpinBox::NoButtons);
                // Arrows stacked vertically, on the right of the field.
                QVERIFY(up->y() < down->y());
                QCOMPARE(up->x(), down->x());
                const QWidget *edit = spin->findChild<QLineEdit *>();
                QVERIFY(edit);
                QVERIFY(up->mapTo(window(), QPoint()).x()
                        > edit->mapTo(window(), QPoint(edit->width() - 1, 0)).x());
            }
            // Layout: « Actuelle » field on the left of the « Initiale » one.
            QVERIFY(window()->findChild<QSpinBox *>(u"stat_"_s + code)->x()
                    < window()->findChild<QSpinBox *>(u"stat_"_s + code + u"_initial"_s)->x());
        }

        auto *current = window()->findChild<QSpinBox *>(u"stat_LUCK"_s);
        auto *initial = window()->findChild<QSpinBox *>(u"stat_LUCK_initial"_s);
        auto *curUp = window()->findChild<QToolButton *>(u"stat_LUCK_up"_s);
        auto *curDown = window()->findChild<QToolButton *>(u"stat_LUCK_down"_s);
        auto *iniUp = window()->findChild<QToolButton *>(u"stat_LUCK_initial_up"_s);
        auto *iniDown = window()->findChild<QToolButton *>(u"stat_LUCK_initial_down"_s);

        // New character: everything at 0, down arrows disabled.
        QVERIFY(!curDown->isEnabled());
        QVERIFY(!iniDown->isEnabled());

        clickVisible(curUp);
        clickVisible(curUp);
        clickVisible(iniUp);
        QCOMPARE(current->value(), 2);
        QCOMPARE(initial->value(), 1);
        QCOMPARE(window()->character().stat(Stat::LUCK), 2);
        QCOMPARE(window()->character().statInitial(Stat::LUCK), 1);
        clickVisible(curDown);
        QCOMPARE(window()->character().stat(Stat::LUCK), 1);

        // The current value may exceed the initial one.
        current->setValue(8);
        initial->setValue(5);
        QCOMPARE(window()->character().stat(Stat::LUCK), 8);
        QCOMPARE(window()->character().statInitial(Stat::LUCK), 5);
        const auto loaded = m_repo->load(window()->character().id());
        QCOMPARE(loaded->stat(Stat::LUCK), 8);
        QCOMPARE(loaded->statInitial(Stat::LUCK), 5);

        current->setValue(Character::kMaxValue);
        QVERIFY(!curUp->isEnabled());
        QVERIFY(curDown->isEnabled());
        initial->setValue(Character::kMinValue);
        QVERIFY(!iniDown->isEnabled());
        QVERIFY(iniUp->isEnabled());
    }

    void everySpinBoxHasVerticalArrows()
    {
        clickVisible(window()->findChild<QToolButton *>(u"addSubSkill_language"_s));
        flushDeletes();
        QVERIFY(window()->findChild<QSpinBox *>(u"subSkillLevel"_s));

        const QList<QSpinBox *> spins = window()->findChildren<QSpinBox *>();
        QVERIFY(spins.size() > 20); // header, stats, skills, sub-skill, finances
        for (QSpinBox *spin : spins)
            QVERIFY2(qobject_cast<ArrowSpinBox *>(spin), qPrintable(spin->objectName()));
        QVERIFY(qobject_cast<ArrowSpinBox *>(window()->findChild<QSpinBox *>(u"rankSpin"_s)));
        QVERIFY(qobject_cast<ArrowSpinBox *>(window()->findChild<QSpinBox *>(u"eddiesSpin"_s)));

        ImplantDialog dialog(u"Cyberbras droit"_s);
        QVERIFY(qobject_cast<ArrowSpinBox *>(dialog.findChild<QSpinBox *>(u"implantHumanityLoss"_s)));
    }

    void wheelOnArrowDoesNotChangeValue()
    {
        auto *spin = qobject_cast<ArrowSpinBox *>(window()->findChild<QSpinBox *>(u"stat_INT"_s));
        QVERIFY(spin);
        sendWheel(spin->upButton(), 120);
        sendWheel(spin->downButton(), -120);
        QCOMPARE(spin->value(), 5);
    }

    void wheelDoesNotChangeValues()
    {
        window()->resize(window()->minimumSize());
        QCoreApplication::processEvents();

        auto *statSpin = window()->findChild<QSpinBox *>(u"stat_INT"_s);
        statSpin->setFocus();
        sendWheel(statSpin, 120);
        QCOMPARE(statSpin->value(), 5);

        auto *combo = window()->findChild<QComboBox *>(u"roleCombo"_s);
        const int roleIndex = combo->currentIndex();
        sendWheel(combo, -120);
        QCOMPARE(combo->currentIndex(), roleIndex);

        auto *scroll = window()->findChild<QScrollArea *>(u"skillsScroll"_s);
        QSpinBox *skillSpin = nullptr;
        for (auto *spin : scroll->widget()->findChildren<QSpinBox *>())
            if (spin->isVisible()) {
                skillSpin = spin;
                break;
            }
        QVERIFY(skillSpin);
        const int before = skillSpin->value();
        const int scrollBefore = scroll->verticalScrollBar()->value();
        sendWheel(skillSpin, -120);
        QCOMPARE(skillSpin->value(), before);
        // Forwarded to the scroll area: the list scrolls down.
        if (scroll->verticalScrollBar()->maximum() > 0)
            QVERIFY(scroll->verticalScrollBar()->value() > scrollBefore);
    }

    void clickOnBackgroundClearsFocus()
    {
        window()->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(window()));
        auto *nameEdit = window()->findChild<QLineEdit *>(u"nameEdit"_s);
        nameEdit->setFocus();
        QVERIFY(nameEdit->hasFocus());

        auto *stats = window()->findChild<QGroupBox *>(u"statsGroup"_s);
        // Title area of the group box: no child widget there.
        const QPoint empty(stats->width() - 2, 2);
        QVERIFY(stats->childAt(empty) == nullptr);
        QTest::mouseClick(stats, Qt::LeftButton, {}, empty);
        QVERIFY(!nameEdit->hasFocus());

        // Same inside the skills area: click on a section label.
        nameEdit->setFocus();
        QVERIFY(nameEdit->hasFocus());
        auto *scroll = window()->findChild<QScrollArea *>(u"skillsScroll"_s);
        auto *label = scroll->widget()->findChild<QLabel *>();
        clickVisible(label);
        QVERIFY(!nameEdit->hasFocus());
    }

    void addSubSkillRow()
    {
        auto *add = window()->findChild<QToolButton *>(u"addSubSkill_language"_s);
        QVERIFY(add);
        QVERIFY(subRows(u"language"_s).isEmpty());
        clickVisible(add);
        QCOMPARE(subRows(u"language"_s).size(), 1);
        clickVisible(add);
        const auto rows = subRows(u"language"_s);
        QCOMPARE(rows.size(), 2);
        QVERIFY(subRows(u"science"_s).isEmpty());

        const std::size_t lang = *skillIndexFromKey(u"language");
        QCOMPARE(window()->character().subSkills(lang).size(), 2);

        // Below the parent, after the existing rows.
        QVERIFY(rows[0]->mapTo(window(), QPoint()).y() > add->mapTo(window(), QPoint()).y());
        QVERIFY(rows[1]->mapTo(window(), QPoint()).y() > rows[0]->mapTo(window(), QPoint()).y());

        // Controls in order: indent, name, "−", level, roll.
        QWidget *row = rows[1];
        auto *name = row->findChild<QLineEdit *>(u"subSkillName"_s);
        auto *remove = row->findChild<QToolButton *>(u"subSkillRemove"_s);
        auto *level = row->findChild<QSpinBox *>(u"subSkillLevel"_s);
        auto *roll = row->findChild<QToolButton *>(u"subSkillRoll"_s);
        QVERIFY(name && remove && level && roll);
        QVERIFY(name->x() > 0); // indent
        QVERIFY(name->geometry().right() < remove->x());
        QVERIFY(remove->geometry().right() < level->x());
        QVERIFY(level->geometry().right() < roll->x());
        QCOMPARE(name->placeholderText(), u"Nom…"_s);
        QCOMPARE(roll->toolTip(), u"Lancer le dé"_s);
        QCOMPARE(window()->focusWidget(), name);

        // Name and level are stored and saved.
        name->setText(u"Japonais"_s);
        emit name->editingFinished();
        level->setValue(3);
        sendWheel(level, 120);
        QCOMPARE(level->value(), 3);
        const auto loaded = m_repo->load(window()->character().id());
        QCOMPARE(loaded->subSkills(lang).size(), 2);
        QCOMPARE(loaded->subSkills(lang)[1], (SubSkill{u"Japonais"_s, 3}));
    }

    void removeEmptySubSkillWithoutConfirmation()
    {
        auto *add = window()->findChild<QToolButton *>(u"addSubSkill_science"_s);
        clickVisible(add);
        clickVisible(add);
        auto rows = subRows(u"science"_s);
        QCOMPARE(rows.size(), 2);
        auto *chimie = rows[1]->findChild<QLineEdit *>(u"subSkillName"_s);
        chimie->setText(u"Chimie"_s);
        emit chimie->editingFinished();

        clickVisible(rows[0]->findChild<QToolButton *>(u"subSkillRemove"_s));
        flushDeletes();
        QCOMPARE(m_confirmCalls, 0);
        rows = subRows(u"science"_s);
        QCOMPARE(rows.size(), 1);
        const std::size_t science = *skillIndexFromKey(u"science");
        QCOMPARE(window()->character().subSkills(science).size(), 1);
        QCOMPARE(window()->character().subSkills(science)[0].name, u"Chimie"_s);
        QCOMPARE(m_repo->load(window()->character().id())->subSkills(science).size(), 1);
    }

    void removeFilledSubSkillAsksConfirmation()
    {
        auto *add = window()->findChild<QToolButton *>(u"addSubSkill_local_expert"_s);
        clickVisible(add);
        auto rows = subRows(u"local_expert"_s);
        QCOMPARE(rows.size(), 1);
        rows[0]->findChild<QSpinBox *>(u"subSkillLevel"_s)->setValue(2);
        auto *remove = rows[0]->findChild<QToolButton *>(u"subSkillRemove"_s);
        const std::size_t expert = *skillIndexFromKey(u"local_expert");

        m_confirmAnswer = false;
        clickVisible(remove);
        flushDeletes();
        QCOMPARE(m_confirmCalls, 1);
        QCOMPARE(subRows(u"local_expert"_s).size(), 1);
        QCOMPARE(window()->character().subSkills(expert).size(), 1);

        m_confirmAnswer = true;
        clickVisible(remove);
        flushDeletes();
        QCOMPARE(m_confirmCalls, 2);
        QVERIFY(subRows(u"local_expert"_s).isEmpty());
        QVERIFY(window()->character().subSkills(expert).isEmpty());
    }

    void columnsFitAtMinimumSize()
    {
        // Also after adding sub-skills (the minimum width is recomputed).
        clickVisible(window()->findChild<QToolButton *>(u"addSubSkill_play_instrument"_s));
        QCoreApplication::processEvents(); // let the minimum sizes propagate
        window()->resize(window()->minimumSize());
        QCoreApplication::processEvents();

        auto *scroll = window()->findChild<QScrollArea *>(u"skillsScroll"_s);
        QVERIFY(scroll->widget()->minimumSizeHint().width() <= scroll->viewport()->width());
        QVERIFY(scroll->widget()->width() <= scroll->viewport()->width());
        QVERIFY(!scroll->horizontalScrollBar()->isVisible());
    }

    void headerAndStatsFullyVisibleAtMinimumSize()
    {
        window()->resize(window()->minimumSize());
        QCoreApplication::processEvents();
        const QRect windowRect = window()->rect();
        for (const auto &groupName : {u"headerGroup"_s, u"statsGroup"_s}) {
            auto *group = window()->findChild<QGroupBox *>(groupName);
            QList<QWidget *> widgets;
            for (auto *w : group->findChildren<QLabel *>())
                widgets.append(w);
            for (auto *w : group->findChildren<QPushButton *>())
                widgets.append(w);
            for (auto *w : group->findChildren<QComboBox *>())
                widgets.append(w);
            QVERIFY(!widgets.isEmpty());
            for (QWidget *w : widgets) {
                QVERIFY2(w->width() >= w->minimumSizeHint().width(), qPrintable(w->objectName()));
                const QRect r(w->mapTo(window(), QPoint()), w->size());
                QVERIFY2(windowRect.contains(r), qPrintable(w->objectName()));
            }
        }
        // Longest ability label still fits after a class change.
        auto *combo = window()->findChild<QComboBox *>(u"roleCombo"_s);
        auto *ability = window()->findChild<QPushButton *>(u"abilityButton"_s);
        for (int i = 0; i < combo->count(); ++i) {
            combo->setCurrentIndex(i);
            QCoreApplication::processEvents();
            QVERIFY(ability->width() >= ability->sizeHint().width());
        }
    }

    void weaponComboTitlesNotSelectable()
    {
        auto *combo = window()->findChild<QComboBox *>(u"weaponTypeCombo"_s);
        QVERIFY(combo);
        auto *model = qobject_cast<QStandardItemModel *>(combo->model());
        QVERIFY(model);
        QCOMPARE(combo->count(), 23 + 2);
        QCOMPARE(combo->itemText(0), u"Mêlée"_s);
        QCOMPARE(combo->itemText(13), u"Distance"_s);
        for (const int title : {0, 13}) {
            QVERIFY(!(model->item(title)->flags() & Qt::ItemIsEnabled));
            QVERIFY(!(model->item(title)->flags() & Qt::ItemIsSelectable));
            QVERIFY(model->item(title)->font().bold());
        }
        // First selectable item chosen by default.
        QCOMPARE(combo->currentIndex(), 1);
        QCOMPARE(combo->currentData().toString(), u"light_melee_cut"_s);

        // Keyboard navigation skips the titles.
        combo->setCurrentIndex(12);
        QTest::keyClick(combo, Qt::Key_Down);
        QCOMPARE(combo->currentIndex(), 14);

        // The wheel never changes it.
        sendWheel(combo, -120);
        QCOMPARE(combo->currentIndex(), 14);
    }

    void addWeaponGoesToRightSection()
    {
        QCOMPARE(weaponWidgets<QLabel>(u"meleeWeapons"_s, u"noWeapon"_s).size(), 1);
        QCOMPARE(weaponWidgets<QLabel>(u"rangedWeapons"_s, u"noWeapon"_s).size(), 1);

        addWeapon(u"heavy_pistol"_s);
        auto names = weaponWidgets<QLineEdit>(u"rangedWeapons"_s, u"weaponName"_s);
        QCOMPARE(names.size(), 1);
        QCOMPARE(names[0]->text(), u"Pistolet lourd"_s);
        QVERIFY(names[0]->isReadOnly());
        QCOMPARE(names[0]->focusPolicy(), Qt::NoFocus);
        QCOMPARE(weaponWidgets<QLineEdit>(u"rangedWeapons"_s, u"weaponAmmo"_s)[0]->text(), u"8"_s);
        QCOMPARE(weaponWidgets<QLineEdit>(u"rangedWeapons"_s, u"weaponAmmoMax"_s)[0]->text(), u"8"_s);
        QVERIFY(weaponWidgets<QLabel>(u"rangedWeapons"_s, u"noWeapon"_s).isEmpty());
        QVERIFY(weaponWidgets<QLineEdit>(u"meleeWeapons"_s, u"weaponName"_s).isEmpty());
        // No alternative mode: no mode list.
        QVERIFY(weaponWidgets<QComboBox>(u"rangedWeapons"_s, u"weaponMode"_s).isEmpty());

        addWeapon(u"medium_melee_rod1"_s);
        names = weaponWidgets<QLineEdit>(u"meleeWeapons"_s, u"weaponName"_s);
        QCOMPARE(names.size(), 1);
        QCOMPARE(names[0]->text(), u"Batte de baseball"_s);
        QVERIFY(weaponWidgets<QLineEdit>(u"meleeWeapons"_s, u"weaponAmmo"_s).isEmpty());

        // Saved, with a full magazine.
        const auto loaded = m_repo->load(window()->character().id());
        QCOMPARE(loaded->weapons(), (QList<WeaponInstance>{{u"heavy_pistol"_s, 8}, {u"medium_melee_rod1"_s, 0}}));
    }

    void removeWeaponAsksConfirmation()
    {
        addWeapon(u"heavy_pistol"_s);
        addWeapon(u"smg"_s);
        const auto removes = weaponWidgets<QToolButton>(u"rangedWeapons"_s, u"weaponRemove"_s);
        QCOMPARE(removes.size(), 2);

        m_confirmAnswer = false;
        clickVisible(removes[0]);
        flushDeletes();
        QCOMPARE(m_confirmCalls, 1);
        QCOMPARE(m_lastQuestion, u"Supprimer l'arme Pistolet lourd ?"_s);
        QCOMPARE(window()->character().weapons().size(), 2);

        m_confirmAnswer = true;
        clickVisible(weaponWidgets<QToolButton>(u"rangedWeapons"_s, u"weaponRemove"_s)[0]);
        flushDeletes();
        QCOMPARE(m_confirmCalls, 2);
        QCOMPARE(window()->character().weapons().size(), 1);
        QCOMPARE(window()->character().weapons()[0].typeId, u"smg"_s);
        const auto names = weaponWidgets<QLineEdit>(u"rangedWeapons"_s, u"weaponName"_s);
        QCOMPARE(names.size(), 1);
        QCOMPARE(names[0]->text(), u"Pistolet-mitrailleur"_s);
        QCOMPARE(m_repo->load(window()->character().id())->weapons().size(), 1);
    }

    void ammoAndReload()
    {
        addWeapon(u"heavy_pistol"_s);
        auto *reload = weaponWidgets<QPushButton>(u"rangedWeapons"_s, u"weaponReload"_s)[0];
        auto *attack = weaponWidgets<QPushButton>(u"rangedWeapons"_s, u"weaponAttack"_s)[0];
        auto *ammo = weaponWidgets<QLineEdit>(u"rangedWeapons"_s, u"weaponAmmo"_s)[0];
        QVERIFY(!reload->isEnabled()); // full magazine

        for (int shot = 1; shot <= 8; ++shot) {
            QVERIFY(attack->isEnabled());
            clickVisible(attack);
            QCOMPARE(ammo->text(), QString::number(8 - shot));
        }
        QCOMPARE(m_rolls.size(), 8);
        QVERIFY(m_rolls[0].text().startsWith(u"Attaque avec Pistolet lourd : "_s));
        QVERIFY(!attack->isEnabled());
        QCOMPARE(attack->toolTip(), u"Munitions insuffisantes — rechargez"_s);
        QVERIFY(reload->isEnabled());
        QCOMPARE(m_repo->load(window()->character().id())->weapons()[0].ammo, 0);

        clickVisible(reload);
        QCOMPARE(ammo->text(), u"8"_s);
        QVERIFY(!reload->isEnabled());
        QVERIFY(attack->isEnabled());
        QCOMPARE(m_repo->load(window()->character().id())->weapons()[0].ammo, 8);

        // Aiming adds the penalty.
        weaponWidgets<QCheckBox>(u"rangedWeapons"_s, u"weaponAim"_s)[0]->setChecked(true);
        clickVisible(attack);
        QVERIFY(m_rolls.last().text().contains(u" - 8(Visée) = "_s));

        // Damage spends no ammunition.
        clickVisible(weaponWidgets<QPushButton>(u"rangedWeapons"_s, u"weaponDamageRoll"_s)[0]);
        QVERIFY(m_rolls.last().text().startsWith(u"Dégâts de Pistolet lourd : "_s));
        QCOMPARE(ammo->text(), u"7"_s);
    }

    void autofireModeRules()
    {
        addWeapon(u"assault_rifle"_s);
        auto *mode = weaponWidgets<QComboBox>(u"rangedWeapons"_s, u"weaponMode"_s)[0];
        auto *aim = weaponWidgets<QCheckBox>(u"rangedWeapons"_s, u"weaponAim"_s)[0];
        auto *attack = weaponWidgets<QPushButton>(u"rangedWeapons"_s, u"weaponAttack"_s)[0];
        auto *damage = weaponWidgets<QPushButton>(u"rangedWeapons"_s, u"weaponDamageRoll"_s)[0];
        auto *ammo = weaponWidgets<QLineEdit>(u"rangedWeapons"_s, u"weaponAmmo"_s)[0];
        QCOMPARE(mode->count(), 3);
        QCOMPARE(mode->itemText(0), u"Normal"_s);

        aim->setChecked(true);
        mode->setCurrentIndex(1); // autofire
        QVERIFY(!aim->isEnabled());
        QVERIFY(!aim->isChecked());
        clickVisible(attack);
        QCOMPARE(ammo->text(), u"15"_s);
        QVERIFY(m_rolls.last().text().startsWith(u"Tir automatique avec Fusil d'assaut : "_s));
        clickVisible(attack);
        QCOMPARE(ammo->text(), u"5"_s);
        QVERIFY(!attack->isEnabled()); // fewer than 10 rounds

        mode->setCurrentIndex(2); // suppressive fire
        QVERIFY(!damage->isEnabled());
        QCOMPARE(damage->toolTip(), u"Le tir de suppression n'inflige pas de dégâts"_s);

        mode->setCurrentIndex(0);
        QVERIFY(attack->isEnabled());
        QVERIFY(aim->isEnabled());
        QVERIFY(damage->isEnabled());

        // The wheel does not change the mode either.
        sendWheel(mode, -120);
        QCOMPARE(mode->currentIndex(), 0);
    }

    void bowHasNoAmmo()
    {
        addWeapon(u"bow"_s);
        QCOMPARE(weaponWidgets<QLineEdit>(u"rangedWeapons"_s, u"weaponAmmo"_s)[0]->text(), u"—"_s);
        QCOMPARE(weaponWidgets<QLineEdit>(u"rangedWeapons"_s, u"weaponAmmoMax"_s)[0]->text(), u"—"_s);
        QVERIFY(weaponWidgets<QPushButton>(u"rangedWeapons"_s, u"weaponReload"_s).isEmpty());
        auto *attack = weaponWidgets<QPushButton>(u"rangedWeapons"_s, u"weaponAttack"_s)[0];
        clickVisible(attack);
        QCOMPARE(m_rolls.size(), 1);
        QVERIFY(attack->isEnabled());
    }

    void switchingTabsKeepsSize()
    {
        // A wide weapon table on the second page.
        addWeapon(u"assault_rifle"_s);
        addWeapon(u"very_heavy_melee_chainsaw"_s);
        // Long texts on the third page wrap instead of widening the window.
        addItem(u"Un titre d'objet particulièrement long et bavard"_s,
                u"Une description très longue. "_s.repeated(30));
        auto *tabs = window()->findChild<QTabWidget *>(u"skillsTabs"_s);
        tabs->setCurrentIndex(0);
        QCoreApplication::processEvents();
        window()->resize(window()->minimumSize());
        QCoreApplication::processEvents();
        const QSize size = window()->size();
        for (const int page : {1, 0, 2, 3, 4, 1, 3, 4, 0}) {
            tabs->setCurrentIndex(page);
            QCoreApplication::processEvents();
            QCOMPARE(window()->size(), size);
        }
        // Both contents fit without a horizontal scroll bar.
        for (const auto &name : {u"skillsScroll"_s, u"weaponsScroll"_s, u"inventoryScroll"_s, u"cyberwareScroll"_s,
                                 u"storiesScroll"_s}) {
            auto *scroll = window()->findChild<QScrollArea *>(name);
            QVERIFY2(scroll->widget()->minimumSizeHint().width() <= scroll->viewport()->width(), qPrintable(name));
            QVERIFY(!scroll->horizontalScrollBar()->isVisible());
        }
    }

    void inventoryStartsEmpty()
    {
        QCOMPARE(itemWidgets<QLabel>(u"noItem"_s).size(), 1);
        QVERIFY(itemWidgets<QLabel>(u"itemTitle"_s).isEmpty());
    }

    void addItemThroughEditor()
    {
        addItem(u"Medkit"_s, u"Soigne 2d6\nUsage unique"_s);
        QCOMPARE(m_editorCalls, 1);
        QCOMPARE(itemTitles(), (QStringList{u"Medkit"_s}));
        const auto descriptions = itemWidgets<QLabel>(u"itemDescription"_s);
        QCOMPARE(descriptions.size(), 1);
        QCOMPARE(descriptions[0]->text(), u"Soigne 2d6\nUsage unique"_s);
        QVERIFY(itemWidgets<QLabel>(u"noItem"_s).isEmpty());
        // Title left of the description, "−" in front of the title.
        const auto removes = itemWidgets<QToolButton>(u"itemRemove"_s);
        QCOMPARE(removes.size(), 1);
        QVERIFY(removes[0]->x() < itemWidgets<QLabel>(u"itemTitle"_s)[0]->x());
        QVERIFY(itemWidgets<QLabel>(u"itemTitle"_s)[0]->x() < descriptions[0]->x());

        const auto loaded = m_repo->load(window()->character().id());
        QVERIFY(loaded);
        QCOMPARE(loaded->inventory(), (QList<InventoryItem>{{u"Medkit"_s, u"Soigne 2d6\nUsage unique"_s}}));
    }

    void cancelledEditorAddsNothing()
    {
        auto *tabs = window()->findChild<QTabWidget *>(u"skillsTabs"_s);
        tabs->setCurrentIndex(2);
        m_nextItem.reset();
        clickVisible(window()->findChild<QToolButton *>(u"addItem"_s));
        flushDeletes();
        QCOMPARE(m_editorCalls, 1);
        QVERIFY(window()->character().inventory().isEmpty());
        QCOMPARE(itemWidgets<QLabel>(u"noItem"_s).size(), 1);
    }

    void removeItemAsksConfirmation()
    {
        addItem(u"Medkit"_s, QString());
        addItem(u"Lampe"_s, u"Torche"_s);
        addItem(u"Corde"_s, QString());
        QCOMPARE(itemTitles(), (QStringList{u"Medkit"_s, u"Lampe"_s, u"Corde"_s}));

        m_confirmAnswer = false;
        clickVisible(itemWidgets<QToolButton>(u"itemRemove"_s)[1]);
        flushDeletes();
        QCOMPARE(m_confirmCalls, 1);
        QCOMPARE(m_lastQuestion, u"Supprimer l'objet Lampe ?"_s);
        QCOMPARE(itemTitles().size(), 3);

        m_confirmAnswer = true;
        clickVisible(itemWidgets<QToolButton>(u"itemRemove"_s)[1]);
        flushDeletes();
        QCOMPARE(m_confirmCalls, 2);
        QCOMPARE(itemTitles(), (QStringList{u"Medkit"_s, u"Corde"_s}));
        QCOMPARE(m_repo->load(window()->character().id())->inventory().size(), 2);
    }

    void longItemTextsDoNotWidenWindow()
    {
        QCoreApplication::processEvents();
        const int minWidth = window()->minimumSizeHint().width();
        addItem(u"Un titre d'objet particulièrement long et bavard"_s,
                u"Une description très longue. "_s.repeated(30));
        QCoreApplication::processEvents();
        QCOMPARE(window()->minimumSizeHint().width(), minWidth);
        auto *scroll = window()->findChild<QScrollArea *>(u"inventoryScroll"_s);
        QVERIFY(scroll->widget()->minimumSizeHint().width() <= scroll->viewport()->width());
        QVERIFY(!scroll->horizontalScrollBar()->isVisible());
    }

    void financesAtBottomOfInventory()
    {
        auto *tabs = window()->findChild<QTabWidget *>(u"skillsTabs"_s);
        tabs->setCurrentIndex(2);
        QCoreApplication::processEvents();
        auto *items = window()->findChild<QGroupBox *>(u"inventoryItems"_s);
        auto *finances = window()->findChild<QGroupBox *>(u"finances"_s);
        auto *eddies = window()->findChild<QSpinBox *>(u"eddiesSpin"_s);
        auto *rent = window()->findChild<QSpinBox *>(u"rentSpin"_s);
        QVERIFY(items && finances && eddies && rent);
        QVERIFY(tabs->widget(2)->isAncestorOf(finances));
        QVERIFY(finances->isAncestorOf(eddies) && finances->isAncestorOf(rent));
        QVERIFY(items->geometry().bottom() < finances->geometry().top());
        QVERIFY(eddies->y() < rent->y());
        QCOMPARE(eddies->value(), 0);
        QCOMPARE(rent->value(), 0);
        QCOMPARE(eddies->maximum(), Character::kMaxMoney);

        // Edited values are saved.
        eddies->setValue(12'500);
        rent->setValue(1'000);
        const auto loaded = m_repo->load(window()->character().id());
        QVERIFY(loaded);
        QCOMPARE(loaded->eddies(), 12'500);
        QCOMPARE(loaded->rent(), 1'000);

        // The wheel never changes them.
        sendWheel(eddies, -120);
        sendWheel(rent, 120);
        QCOMPARE(eddies->value(), 12'500);
        QCOMPARE(rent->value(), 1'000);
    }

    void cyberwareSectionsInGrid()
    {
        showCyberwareTab();
        const QStringList keys{u"cyberaudio"_s, u"right_cybereye"_s, u"left_cybereye"_s, u"right_cyberarm"_s,
                               u"left_cyberarm"_s, u"neural_link"_s, u"right_cyberleg"_s, u"left_cyberleg"_s,
                               u"internal"_s, u"external"_s, u"fashionware"_s, u"borgware"_s};
        auto *tabs = window()->findChild<QTabWidget *>(u"skillsTabs"_s);
        for (qsizetype i = 0; i < keys.size(); ++i) {
            QGroupBox *group = cyberGroup(keys[i]);
            QVERIFY2(group, qPrintable(keys[i]));
            QVERIFY(tabs->widget(3)->isAncestorOf(group));
            auto *active = group->findChild<QCheckBox *>(u"cyberActive"_s);
            QVERIFY(active);
            QVERIFY(!active->isChecked());
            QCOMPARE(active->text(), cyberSectionInfo(std::size_t(i)).nameFr.toString());
            // Inactive: "+" disabled, free slots shown greyed out.
            QVERIFY(!group->findChild<QToolButton *>(u"addImplant"_s)->isEnabled());
            const auto free = cyberWidgets<QLabel>(keys[i], u"freeSlot"_s);
            QCOMPARE(free.size(), qsizetype(cyberSectionInfo(std::size_t(i)).slotCount));
            QVERIFY(!free[0]->isEnabled());
        }
        // 3 columns: same row for 0..2, next row for 3.
        QCOMPARE(cyberGroup(keys[0])->y(), cyberGroup(keys[2])->y());
        QVERIFY(cyberGroup(keys[0])->x() < cyberGroup(keys[1])->x());
        QVERIFY(cyberGroup(keys[1])->x() < cyberGroup(keys[2])->x());
        QCOMPARE(cyberGroup(keys[3])->x(), cyberGroup(keys[0])->x());
        QVERIFY(cyberGroup(keys[3])->y() > cyberGroup(keys[0])->y());
        QCOMPARE(cyberGroup(keys[11])->x(), cyberGroup(keys[2])->x());

        auto *total = window()->findChild<QLabel *>(u"humanityTotal"_s);
        QVERIFY(total);
        QCOMPARE(total->text(), u"Perte d'humanité totale : 0"_s);
        QVERIFY(total->y() < cyberGroup(keys[0])->y());
    }

    void addImplantInActiveSection()
    {
        showCyberwareTab();
        const QString key = u"right_cyberarm"_s;
        const std::size_t index = *cyberSectionIndexFromKey(key);
        auto *active = cyberGroup(key)->findChild<QCheckBox *>(u"cyberActive"_s);
        auto *add = cyberGroup(key)->findChild<QToolButton *>(u"addImplant"_s);
        clickVisible(active);
        flushDeletes();
        QVERIFY(active->isChecked());
        QVERIFY(add->isEnabled());
        QVERIFY(window()->character().cyberSectionActive(index));
        QVERIFY(cyberWidgets<QLabel>(key, u"freeSlot"_s)[0]->isEnabled());

        addImplant(key, Implant{u"Lance-grappin"_s, 7, u"30 m"_s});
        QCOMPARE(m_implantEditorSections, (QList<std::size_t>{index}));
        QCOMPARE(cyberWidgets<QLabel>(key, u"implantName"_s).size(), 1);
        QCOMPARE(cyberWidgets<QLabel>(key, u"implantName"_s)[0]->text(), u"Lance-grappin"_s);
        QCOMPARE(cyberWidgets<QLabel>(key, u"implantHumanityLoss"_s)[0]->text(), u"−7 HUM"_s);
        QCOMPARE(cyberWidgets<QLabel>(key, u"implantDescription"_s)[0]->text(), u"30 m"_s);
        QCOMPARE(cyberWidgets<QLabel>(key, u"freeSlot"_s).size(), 3);
        QCOMPARE(cyberGroup(key)->findChild<QLabel *>(u"cyberCount"_s)->text(), u"1/4"_s);
        QCOMPARE(window()->findChild<QLabel *>(u"humanityTotal"_s)->text(), u"Perte d'humanité totale : 7"_s);
        // The base piece can no longer be removed.
        QVERIFY(!active->isEnabled());

        // Cancelled pop-up: nothing added.
        m_nextImplant.reset();
        clickVisible(add);
        flushDeletes();
        QCOMPARE(m_implantEditorSections.size(), 2);
        QCOMPARE(window()->character().implants(index).size(), 1);

        // Full section: "+" disabled.
        for (int i = 0; i < 3; ++i)
            addImplant(key, Implant{u"I%1"_s.arg(i), 1, {}});
        QVERIFY(!add->isEnabled());
        QVERIFY(cyberWidgets<QLabel>(key, u"freeSlot"_s).isEmpty());

        const auto loaded = m_repo->load(window()->character().id());
        QVERIFY(loaded);
        QVERIFY(loaded->cyberSectionActive(index));
        QCOMPARE(loaded->implants(index).size(), 4);
        QCOMPARE(loaded->totalHumanityLoss(), 10);
    }

    void removeImplantAsksConfirmation()
    {
        showCyberwareTab();
        const QString key = u"cyberaudio"_s;
        const std::size_t index = *cyberSectionIndexFromKey(key);
        auto *active = cyberGroup(key)->findChild<QCheckBox *>(u"cyberActive"_s);
        clickVisible(active);
        addImplant(key, Implant{u"Amplificateur"_s, 3, {}});
        addImplant(key, Implant{u"Détecteur radio"_s, 2, {}});

        m_confirmAnswer = false;
        clickVisible(cyberWidgets<QToolButton>(key, u"implantRemove"_s)[0]);
        flushDeletes();
        QCOMPARE(m_confirmCalls, 1);
        QCOMPARE(m_lastQuestion, u"Retirer l'implant Amplificateur de Kit cyberaudio ?"_s);
        QCOMPARE(cyberWidgets<QLabel>(key, u"implantName"_s).size(), 2);

        m_confirmAnswer = true;
        clickVisible(cyberWidgets<QToolButton>(key, u"implantRemove"_s)[0]);
        flushDeletes();
        const auto names = cyberWidgets<QLabel>(key, u"implantName"_s);
        QCOMPARE(names.size(), 1);
        QCOMPARE(names[0]->text(), u"Détecteur radio"_s);
        QCOMPARE(window()->findChild<QLabel *>(u"humanityTotal"_s)->text(), u"Perte d'humanité totale : 2"_s);
        QVERIFY(!active->isEnabled());

        // Empty again: the base piece can be removed.
        clickVisible(cyberWidgets<QToolButton>(key, u"implantRemove"_s)[0]);
        flushDeletes();
        QVERIFY(active->isEnabled());
        clickVisible(active);
        flushDeletes();
        QVERIFY(!active->isChecked());
        QVERIFY(!window()->character().cyberSectionActive(index));
        QVERIFY(!m_repo->load(window()->character().id())->cyberSectionActive(index));
    }

    void implantDialogRequiresName()
    {
        ImplantDialog dialog(u"Cyberbras droit"_s);
        QVERIFY(dialog.windowTitle().contains(u"Cyberbras droit"_s));
        auto *name = dialog.findChild<QLineEdit *>(u"implantName"_s);
        auto *loss = dialog.findChild<QSpinBox *>(u"implantHumanityLoss"_s);
        auto *description = dialog.findChild<QPlainTextEdit *>(u"implantDescription"_s);
        auto *buttons = dialog.findChild<QDialogButtonBox *>();
        QVERIFY(name && loss && description && buttons);
        QCOMPARE(loss->minimum(), 0);
        QCOMPARE(loss->maximum(), 100);
        QPushButton *ok = buttons->button(QDialogButtonBox::Ok);
        QVERIFY(!ok->isEnabled());
        name->setText(u"  "_s);
        QVERIFY(!ok->isEnabled());
        name->setText(u" Sandevistan "_s);
        QVERIFY(ok->isEnabled());
        loss->setValue(7);
        description->setPlainText(u"Accélère\n"_s);
        QCOMPARE(dialog.implant(), (Implant{u"Sandevistan"_s, 7, u"Accélère"_s}));
    }

    void itemDialogRequiresTitle()
    {
        InventoryItemDialog dialog;
        auto *title = dialog.findChild<QLineEdit *>(u"itemTitle"_s);
        auto *description = dialog.findChild<QPlainTextEdit *>(u"itemDescription"_s);
        auto *buttons = dialog.findChild<QDialogButtonBox *>();
        QVERIFY(title && description && buttons);
        QPushButton *ok = buttons->button(QDialogButtonBox::Ok);
        QVERIFY(!ok->isEnabled());
        title->setText(u"   "_s);
        QVERIFY(!ok->isEnabled());
        title->setText(u"  Medkit "_s);
        QVERIFY(ok->isEnabled());
        description->setPlainText(u"Soigne\n2d6\n\n"_s);
        QCOMPARE(dialog.item(), (InventoryItem{u"Medkit"_s, u"Soigne\n2d6"_s}));
        title->clear();
        QVERIFY(!ok->isEnabled());
    }

    void storiesStartEmpty()
    {
        showStoriesTab();
        QCOMPARE(weaponWidgets<QLabel>(u"storiesList"_s, u"noStory"_s).size(), 1);
        QVERIFY(stories().isEmpty());
        auto *add = window()->findChild<QPushButton *>(u"addStory"_s);
        QVERIFY(add);
        QCOMPARE(add->text(), u"Ajouter une histoire"_s);
    }

    void addStoryThroughEditor()
    {
        addStory(u"Enfance"_s, u"Née à Watson\nOrpheline"_s);
        addStory(u"Premier job"_s, u"Livreuse pour Arasaka"_s);
        QCOMPARE(m_storyEditorCalls, 2);
        QCOMPARE(storyTitles(), (QStringList{u"Enfance"_s, u"Premier job"_s}));
        QVERIFY(weaponWidgets<QLabel>(u"storiesList"_s, u"noStory"_s).isEmpty());

        // Title above the description, arrow left of the title, "−" at its right.
        StoryWidget *story = stories().first();
        QCOMPARE(story->descriptionEdit()->label()->text(), u"Née à Watson\nOrpheline"_s);
        QVERIFY(story->titleEdit()->geometry().bottom() < story->descriptionEdit()->geometry().top());
        QVERIFY(story->toggleButton()->x() < story->titleEdit()->x());
        QVERIFY(story->removeButton()->x() > story->titleEdit()->geometry().right());

        const auto loaded = m_repo->load(window()->character().id());
        QVERIFY(loaded);
        QCOMPARE(loaded->stories(), (QList<Story>{{u"Enfance"_s, u"Née à Watson\nOrpheline"_s},
                                                  {u"Premier job"_s, u"Livreuse pour Arasaka"_s}}));
    }

    void cancelledStoryAddsNothing()
    {
        showStoriesTab();
        clickVisible(window()->findChild<QPushButton *>(u"addStory"_s));
        QCOMPARE(m_storyEditorCalls, 1);
        QVERIFY(window()->character().stories().isEmpty());
        QVERIFY(stories().isEmpty());
    }

    void duplicateStoryIsRefused()
    {
        addStory(u"Enfance"_s, u"A"_s);
        addStory(u" enfance "_s, u"B"_s);
        QCOMPARE(storyTitles(), (QStringList{u"Enfance"_s}));
        QCOMPARE(m_warnings.size(), 1);
        QVERIFY(m_warnings[0].contains(u"déjà utilisé"_s));
    }

    void renameStoryInPlace()
    {
        addStory(u"Enfance"_s, u"A"_s);
        addStory(u"Premier job"_s, u"B"_s);
        editInPlace(stories()[0]->titleEdit(), u"  Jeunesse "_s);
        QCOMPARE(storyTitles(), (QStringList{u"Jeunesse"_s, u"Premier job"_s}));
        QCOMPARE(m_repo->load(window()->character().id())->stories().at(0).title, u"Jeunesse"_s);
        QVERIFY(m_warnings.isEmpty());

        // Same title as another story: refused with a warning, previous title kept.
        editInPlace(stories()[0]->titleEdit(), u"PREMIER JOB"_s);
        QCOMPARE(m_warnings.size(), 1);
        QCOMPARE(storyTitles(), (QStringList{u"Jeunesse"_s, u"Premier job"_s}));
        QCOMPARE(window()->character().stories().at(0).title, u"Jeunesse"_s);

        // Empty title: silently refused.
        editInPlace(stories()[0]->titleEdit(), u"   "_s);
        QCOMPARE(m_warnings.size(), 1);
        QCOMPARE(storyTitles(), (QStringList{u"Jeunesse"_s, u"Premier job"_s}));

        // Only the case changes: its own title is not a duplicate.
        editInPlace(stories()[0]->titleEdit(), u"JEUNESSE"_s);
        QCOMPARE(m_warnings.size(), 1);
        QCOMPARE(window()->character().stories().at(0).title, u"JEUNESSE"_s);
    }

    void escapeCancelsInPlaceEdit()
    {
        addStory(u"Enfance"_s, u"A"_s);
        EditableLabel *title = stories()[0]->titleEdit();
        clickVisible(title->label());
        auto *line = qobject_cast<QLineEdit *>(title->editor());
        QVERIFY(line);
        line->setText(u"Autre"_s);
        QTest::keyClick(line, Qt::Key_Escape);
        QVERIFY(!title->isEditing());
        QCOMPARE(title->label()->text(), u"Enfance"_s);
        QCOMPARE(window()->character().stories().at(0).title, u"Enfance"_s);
    }

    void editStoryDescriptionInPlace()
    {
        addStory(u"Enfance"_s, u"A"_s);
        editInPlace(stories()[0]->descriptionEdit(), u"Ligne 1\nLigne 2\n\n"_s);
        QCOMPARE(stories()[0]->descriptionEdit()->label()->text(), u"Ligne 1\nLigne 2"_s);
        QCOMPARE(m_repo->load(window()->character().id())->stories().at(0).description, u"Ligne 1\nLigne 2"_s);

        // Empty description: refused, previous text kept.
        editInPlace(stories()[0]->descriptionEdit(), u"  \n"_s);
        QCOMPARE(stories()[0]->descriptionEdit()->label()->text(), u"Ligne 1\nLigne 2"_s);
        QCOMPARE(window()->character().stories().at(0).description, u"Ligne 1\nLigne 2"_s);
    }

    void toggleStoryDescription()
    {
        addStory(u"Enfance"_s, u"A"_s);
        addStory(u"Premier job"_s, u"B"_s);
        StoryWidget *story = stories()[0];
        QCOMPARE(story->toggleButton()->arrowType(), Qt::DownArrow);
        QVERIFY(story->descriptionEdit()->isVisible());

        clickVisible(story->toggleButton());
        QCOMPARE(story->toggleButton()->arrowType(), Qt::UpArrow);
        QVERIFY(!story->descriptionEdit()->isVisible());
        QVERIFY(story->titleEdit()->isVisible());

        // The state survives a rebuild of the list (another story removed).
        m_confirmAnswer = true;
        clickVisible(stories()[1]->removeButton());
        flushDeletes();
        QCOMPARE(stories().size(), 1);
        story = stories()[0];
        QVERIFY(story->isCollapsed());
        QVERIFY(!story->descriptionEdit()->isVisible());

        clickVisible(story->toggleButton());
        QCOMPARE(story->toggleButton()->arrowType(), Qt::DownArrow);
        QVERIFY(story->descriptionEdit()->isVisible());
    }

    void removeStoryAsksConfirmation()
    {
        addStory(u"Enfance"_s, u"A"_s);
        m_confirmAnswer = false;
        clickVisible(stories()[0]->removeButton());
        flushDeletes();
        QCOMPARE(m_confirmCalls, 1);
        QVERIFY(m_lastQuestion.contains(u"Enfance"_s));
        QCOMPARE(stories().size(), 1);

        m_confirmAnswer = true;
        clickVisible(stories()[0]->removeButton());
        flushDeletes();
        QCOMPARE(m_confirmCalls, 2);
        QVERIFY(stories().isEmpty());
        QCOMPARE(weaponWidgets<QLabel>(u"storiesList"_s, u"noStory"_s).size(), 1);
        QVERIFY(m_repo->load(window()->character().id())->stories().isEmpty());
    }

    void closingCommitsInPlaceEdit()
    {
        addStory(u"Enfance"_s, u"A"_s);
        EditableLabel *description = stories()[0]->descriptionEdit();
        clickVisible(description->label());
        auto *area = qobject_cast<QTextEdit *>(description->editor());
        QVERIFY(area);
        area->setPlainText(u"Tapé avant de fermer"_s);
        window()->close();
        QCOMPARE(m_repo->load(window()->character().id())->stories().at(0).description,
                 u"Tapé avant de fermer"_s);
    }

    void storyDialogValidation()
    {
        QStringList taken{u"Enfance"_s};
        QStringList warnings;
        StoryDialog dialog([&taken](const QString &t) { return taken.contains(t, Qt::CaseInsensitive); });
        dialog.setWarningHandler([&warnings](const QString &text) { warnings << text; });
        auto *title = dialog.findChild<QLineEdit *>(u"storyTitle"_s);
        auto *description = dialog.findChild<QPlainTextEdit *>(u"storyDescription"_s);
        auto *buttons = dialog.findChild<QDialogButtonBox *>();
        QVERIFY(title && description && buttons);
        QPushButton *ok = buttons->button(QDialogButtonBox::Ok);
        QVERIFY(!ok->isEnabled());
        title->setText(u"  Premier job "_s);
        QVERIFY(!ok->isEnabled()); // description still empty
        description->setPlainText(u"  \n"_s);
        QVERIFY(!ok->isEnabled());
        description->setPlainText(u"Livreuse\n\n"_s);
        QVERIFY(ok->isEnabled());
        QCOMPARE(dialog.story(), (Story{u"Premier job"_s, u"Livreuse"_s}));

        // A title already used keeps the pop-up open with a warning.
        dialog.show();
        title->setText(u"enfance"_s);
        ok->click();
        QCOMPARE(warnings.size(), 1);
        QVERIFY(dialog.isVisible());
        QCOMPARE(dialog.result(), 0);

        title->setText(u"Premier job"_s);
        ok->click();
        QCOMPARE(warnings.size(), 1);
        QVERIFY(!dialog.isVisible());
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
    }

    void refusesResizeBelowMinimum()
    {
        const QSize min = window()->minimumSize();
        QVERIFY(min.width() > 10 && min.height() > 10);
        window()->resize(10, 10);
        QCoreApplication::processEvents();
        QVERIFY(window()->width() >= min.width());
        QVERIFY(window()->height() >= min.height());
    }
};

QTEST_MAIN(TestSheet)
#include "tst_sheet.moc"
