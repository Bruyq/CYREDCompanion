#pragma once

#include <QDialog>
#include <QUuid>

namespace Ui { class CharacterSelectDialog; }
namespace cyred { class CharacterRepository; }

class CharacterSelectDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CharacterSelectDialog(const cyred::CharacterRepository &repo, QWidget *parent = nullptr);
    ~CharacterSelectDialog() override;

    void refresh();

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
};
