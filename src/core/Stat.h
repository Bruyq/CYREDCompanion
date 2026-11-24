#pragma once

#include <QStringView>

#include <array>
#include <cstddef>
#include <optional>

namespace cyred {

// The 10 Cyberpunk RED statistics, in the order shown on the sheet.
enum class Stat { INT, REF, DEX, TECH, COOL, WILL, LUCK, MOVE, BODY, EMP };

struct StatInfo {
    Stat stat;
    QStringView code;    // abbreviation shown in roll results, also the JSON key
    QStringView nameFr;  // display name
    QStringView nameEn;
};

inline constexpr std::array<StatInfo, 10> kStats{{
    {Stat::INT,  u"INT",  u"Intelligence", u"Intelligence"},
    {Stat::REF,  u"REF",  u"Réflexes",     u"Reflexes"},
    {Stat::DEX,  u"DEX",  u"Dextérité",    u"Dexterity"},
    {Stat::TECH, u"TECH", u"Technique",    u"Technique"},
    {Stat::COOL, u"COOL", u"Sang-froid",   u"Cool"},
    {Stat::WILL, u"WILL", u"Volonté",      u"Willpower"},
    {Stat::LUCK, u"LUCK", u"Chance",       u"Luck"},
    {Stat::MOVE, u"MOVE", u"Mouvement",    u"Move"},
    {Stat::BODY, u"BODY", u"Corps",        u"Body"},
    {Stat::EMP,  u"EMP",  u"Empathie",     u"Empathy"},
}};

inline constexpr std::size_t kStatCount = kStats.size();

constexpr std::size_t statIndex(Stat s) { return static_cast<std::size_t>(s); }

const StatInfo &statInfo(Stat s);
QStringView statCode(Stat s);
QStringView statName(Stat s);
std::optional<Stat> statFromCode(QStringView code);

} // namespace cyred
