#pragma once

#include "core/Character.h"

#include <QList>
#include <QString>
#include <QUuid>

#include <expected>
#include <optional>

namespace cyred {

// Stores one JSON file per character, named "<uuid>.json", in a directory.
class CharacterRepository
{
public:
    explicit CharacterRepository(QString directory = defaultDirectory());

    // AppDataLocation + "/characters/"
    static QString defaultDirectory();

    const QString &directory() const { return m_dir; }

    // All readable characters, sorted by name (case-insensitive).
    QList<Character> list() const;
    std::optional<Character> load(const QUuid &id) const;
    bool save(const Character &character) const;
    bool remove(const QUuid &id) const;

    // Case-insensitive; the character identified by `exclude` is ignored.
    bool isNameTaken(const QString &name, const QUuid &exclude = {}) const;

    // Validates the name, creates and saves a new character.
    std::expected<Character, QString> create(const QString &name) const;
    // Validates the new name, then renames and saves `character` (its file is unchanged).
    std::expected<void, QString> rename(Character &character, const QString &newName) const;

    QString filePath(const QUuid &id) const;

private:
    std::optional<QString> validateName(const QString &name, const QUuid &exclude) const;
    bool ensureDirectory() const;

    QString m_dir;
};

} // namespace cyred
