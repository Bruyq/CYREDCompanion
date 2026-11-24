#include "core/CharacterRepository.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace cyred {

CharacterRepository::CharacterRepository(QString directory)
    : m_dir(std::move(directory))
{
    ensureDirectory();
}

QString CharacterRepository::defaultDirectory()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + u"/characters/"_s;
}

bool CharacterRepository::ensureDirectory() const
{
    return QDir().mkpath(m_dir);
}

QString CharacterRepository::filePath(const QUuid &id) const
{
    return QDir(m_dir).filePath(id.toString(QUuid::WithoutBraces) + u".json"_s);
}

QList<Character> CharacterRepository::list() const
{
    QList<Character> result;
    const QDir dir(m_dir);
    const auto files = dir.entryList({u"*.json"_s}, QDir::Files);
    for (const QString &fileName : files) {
        QFile f(dir.filePath(fileName));
        if (!f.open(QIODevice::ReadOnly))
            continue;
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        if (!doc.isObject())
            continue;
        Character c = Character::fromJson(doc.object());
        // The file name is the authoritative identifier.
        const QUuid fileId = QUuid::fromString(QFileInfo(fileName).completeBaseName());
        if (fileId.isNull())
            continue;
        c.setId(fileId);
        result.append(std::move(c));
    }
    std::ranges::sort(result, [](const Character &a, const Character &b) {
        return a.name().compare(b.name(), Qt::CaseInsensitive) < 0;
    });
    return result;
}

std::optional<Character> CharacterRepository::load(const QUuid &id) const
{
    QFile f(filePath(id));
    if (!f.open(QIODevice::ReadOnly))
        return std::nullopt;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    if (!doc.isObject())
        return std::nullopt;
    Character c = Character::fromJson(doc.object());
    c.setId(id);
    return c;
}

bool CharacterRepository::save(const Character &character) const
{
    if (!ensureDirectory())
        return false;
    QSaveFile f(filePath(character.id()));
    if (!f.open(QIODevice::WriteOnly))
        return false;
    f.write(QJsonDocument(character.toJson()).toJson(QJsonDocument::Indented));
    return f.commit();
}

bool CharacterRepository::remove(const QUuid &id) const
{
    return QFile::remove(filePath(id));
}

bool CharacterRepository::isNameTaken(const QString &name, const QUuid &exclude) const
{
    const QString trimmed = name.trimmed();
    const auto all = list();
    return std::ranges::any_of(all, [&](const Character &c) {
        return c.id() != exclude && c.name().trimmed().compare(trimmed, Qt::CaseInsensitive) == 0;
    });
}

std::optional<QString> CharacterRepository::validateName(const QString &name, const QUuid &exclude) const
{
    if (name.trimmed().isEmpty())
        return u"Le nom du personnage ne peut pas être vide."_s;
    if (isNameTaken(name, exclude))
        return u"Un personnage nommé « %1 » existe déjà."_s.arg(name.trimmed());
    return std::nullopt;
}

std::expected<Character, QString> CharacterRepository::create(const QString &name) const
{
    if (auto error = validateName(name, {}))
        return std::unexpected(*error);
    Character c(name.trimmed());
    if (!save(c))
        return std::unexpected(u"Impossible d'enregistrer le personnage dans %1."_s.arg(m_dir));
    return c;
}

std::expected<void, QString> CharacterRepository::rename(Character &character, const QString &newName) const
{
    if (auto error = validateName(newName, character.id()))
        return std::unexpected(*error);
    character.setName(newName.trimmed());
    if (!save(character))
        return std::unexpected(u"Impossible d'enregistrer le personnage dans %1."_s.arg(m_dir));
    return {};
}

} // namespace cyred
