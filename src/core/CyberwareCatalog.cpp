#include "core/CyberwareCatalog.h"

namespace cyred {

namespace {
constexpr bool sameKey(QStringView a, QStringView b)
{
    if (a.size() != b.size())
        return false;
    for (qsizetype i = 0; i < a.size(); ++i)
        if (a.utf16()[i] != b.utf16()[i])
            return false;
    return true;
}

constexpr bool keysAreUnique()
{
    for (std::size_t i = 0; i < kCyberSections.size(); ++i)
        for (std::size_t j = i + 1; j < kCyberSections.size(); ++j)
            if (sameKey(kCyberSections[i].key, kCyberSections[j].key))
                return false;
    return true;
}
static_assert(keysAreUnique(), "cyberware section keys must be unique");

constexpr bool everySectionHasSlots()
{
    for (const auto &s : kCyberSections)
        if (s.slotCount <= 0)
            return false;
    return true;
}
static_assert(everySectionHasSlots(), "every cyberware section needs at least one slot");
} // namespace

const CyberSectionInfo &cyberSectionInfo(std::size_t index)
{
    return kCyberSections.at(index);
}

std::optional<std::size_t> cyberSectionIndexFromKey(QStringView key)
{
    for (std::size_t i = 0; i < kCyberSections.size(); ++i)
        if (kCyberSections[i].key == key)
            return i;
    return std::nullopt;
}

} // namespace cyred
