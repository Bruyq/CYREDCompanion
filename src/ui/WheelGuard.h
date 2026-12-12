#pragma once

#include <QObject>

class QWidget;

// Event filter that prevents the mouse wheel from changing a value widget
// (QSpinBox, QComboBox). If the widget lives inside a QScrollArea, the wheel
// event is forwarded to the scroll area's viewport so the list still scrolls;
// otherwise it is simply swallowed.
class WheelGuard : public QObject
{
    Q_OBJECT

public:
    explicit WheelGuard(QObject *parent = nullptr);

    // Installs the filter on `widget` and gives it Qt::StrongFocus
    // (no focus on wheel).
    void protect(QWidget *widget);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
};
