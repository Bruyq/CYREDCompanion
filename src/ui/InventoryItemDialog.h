#pragma once

#include "core/Character.h"

#include <QDialog>

class QDialogButtonBox;
class QLineEdit;
class QPlainTextEdit;

// Pop-up asking for the title (required) and the description (optional, multi-line)
// of a new inventory item.
class InventoryItemDialog : public QDialog
{
    Q_OBJECT

public:
    explicit InventoryItemDialog(QWidget *parent = nullptr);

    // Title trimmed, description with trailing whitespace removed.
    cyred::InventoryItem item() const;

private:
    void updateOkButton();

    QLineEdit *m_title;
    QPlainTextEdit *m_description;
    QDialogButtonBox *m_buttons;
};
