#include "core/SkillCatalog.h"

namespace cyred {

namespace {
constexpr bool sameText(QStringView a, QStringView b)
{
    if (a.size() != b.size())
        return false;
    for (qsizetype i = 0; i < a.size(); ++i)
        if (a[i] != b[i])
            return false;
    return true;
}
} // namespace

static_assert([] {
    for (std::size_t i = 0; i < kSkills.size(); ++i)
        for (std::size_t j = i + 1; j < kSkills.size(); ++j)
            if (sameText(kSkills[i].key, kSkills[j].key))
                return false;
    return true;
}(), "skill keys must be unique");

const SkillInfo &skillInfo(std::size_t index)
{
    return kSkills.at(index);
}

QStringView skillCategoryName(SkillCategory c)
{
    for (const auto &info : kSkillCategories)
        if (info.category == c)
            return info.nameFr;
    return {};
}

std::optional<std::size_t> skillIndexFromKey(QStringView key)
{
    for (std::size_t i = 0; i < kSkills.size(); ++i)
        if (kSkills[i].key == key)
            return i;
    return std::nullopt;
}

} // namespace cyred
