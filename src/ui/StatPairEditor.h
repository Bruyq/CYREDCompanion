#pragma once

#include <QWidget>

class QSpinBox;

// Editor for a stat with a current and an initial value (LUCK, EMP), on one line:
//   « Actuelle : [v][▲▼]   Initiale : [v][▲▼] »
// Each value field has its own up/down arrow buttons stacked vertically on its
// right (±1). The two values are independent: the current value may exceed the
// initial one.
//
// Object names: spins `stat_<code>` / `stat_<code>_initial`, arrow buttons
// `<spin name>_up` / `<spin name>_down`.
class StatPairEditor : public QWidget
{
    Q_OBJECT

public:
    StatPairEditor(const QString &code, int current, int initial, QWidget *parent = nullptr);

    QSpinBox *currentSpin() const { return m_current; }
    QSpinBox *initialSpin() const { return m_initial; }

private:
    QSpinBox *m_current = nullptr;
    QSpinBox *m_initial = nullptr;
};
