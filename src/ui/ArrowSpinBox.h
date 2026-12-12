#pragma once

#include <QRect>
#include <QSpinBox>

class QToolButton;

// QSpinBox whose step buttons are two arrow buttons stacked vertically on the
// right of the field (▲ above ▼, ±1 each), instead of the style's buttons.
// Every numeric field of the application uses it.
//
// The style's own buttons are hidden (NoButtons); the frame and the edit field
// are drawn in the left part of the widget, the arrows fill the right strip.
// The arrows are children of the spin box: a wheel event over them reaches the
// spin box, so WheelGuard keeps working. They are disabled at the bounds.
class ArrowSpinBox : public QSpinBox
{
    Q_OBJECT

public:
    explicit ArrowSpinBox(QWidget *parent = nullptr);

    QToolButton *upButton() const { return m_up; }
    QToolButton *downButton() const { return m_down; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    int arrowsWidth() const;
    QRect fieldRect() const;
    void updateGeometries();
    void updateArrows();

    QToolButton *m_up = nullptr;
    QToolButton *m_down = nullptr;
};
