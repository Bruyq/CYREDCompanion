#pragma once

#include "core/Character.h"

#include <QDialog>

class QDialogButtonBox;
class QLineEdit;
class QPlainTextEdit;
class QSpinBox;

// Pop-up asking for a new implant: name (required), humanity loss 0–100 and
// description (optional, multi-line).
class ImplantDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ImplantDialog(const QString &sectionName, QWidget *parent = nullptr);

    // Name trimmed, description with trailing whitespace removed.
    cyred::Implant implant() const;

private:
    void updateOkButton();

    QLineEdit *m_name;
    QSpinBox *m_humanityLoss;
    QPlainTextEdit *m_description;
    QDialogButtonBox *m_buttons;
};
