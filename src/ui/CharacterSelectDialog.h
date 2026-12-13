#pragma once

#include <QDialog>
#include <QUuid>

#include <functional>

namespace Ui { class CharacterSelectDialog; }
namespace cyred { class CharacterRepository; }

class CharacterSelectDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CharacterSelectDialog(const cyred::CharacterRepository &repo, QWidget *parent = nullptr);
    ~CharacterSelectDialog() override;

    void refresh();
    // Tells whether a character's sheet is open; an open character cannot be deleted.
    void setOpenCheck(std::function<bool(const QUuid &id)> check) { m_isOpen = std::move(check); }

signals:
    void characterChosen(const QUuid &id);

private:
    void createCharacter();
    void openSelected();
    void deleteSelected();
    void updateButtons();
    QUuid selectedId() const;

    Ui::CharacterSelectDialog *ui;
    const cyred::CharacterRepository &m_repo;
    std::function<bool(const QUuid &id)> m_isOpen;
};
