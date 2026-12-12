#pragma once

#include <QStringView>

#include <array>
#include <cstddef>
#include <optional>

namespace cyred {

// A cyberware section: a base piece (cyberarm, cybereye…) that, once installed,
// offers a fixed number of slots for implants.
struct CyberSectionInfo {
    QStringView key;    // stable JSON identifier
    QStringView nameFr; // display name of the base piece
    int slotCount;
};

// Display order (row by row in a 3-column grid).
inline constexpr std::array<CyberSectionInfo, 12> kCyberSections{{
    {u"cyberaudio",      u"Kit cyberaudio",         3},
    {u"right_cybereye",  u"Cyberœil droit",         3},
    {u"left_cybereye",   u"Cyberœil gauche",        3},
    {u"right_cyberarm",  u"Cyberbras droit",        4},
    {u"left_cyberarm",   u"Cyberbras gauche",       4},
    {u"neural_link",     u"Câblage neural",         5},
    {u"right_cyberleg",  u"Cyberjambe droite",      3},
    {u"left_cyberleg",   u"Cyberjambe gauche",      3},
    {u"internal",        u"Cyberimplants internes", 7},
    {u"external",        u"Cyberimplants externes", 7},
    {u"fashionware",     u"Cyberfashion",           7},
    {u"borgware",        u"Cyborgimplants",         7},
}};

inline constexpr std::size_t kCyberSectionCount = kCyberSections.size();

const CyberSectionInfo &cyberSectionInfo(std::size_t index);
std::optional<std::size_t> cyberSectionIndexFromKey(QStringView key);

} // namespace cyred
