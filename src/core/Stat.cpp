#include "core/Stat.h"

namespace cyred {

static_assert([] {
    for (std::size_t i = 0; i < kStats.size(); ++i)
        if (statIndex(kStats[i].stat) != i)
            return false;
    return true;
}(), "kStats must be ordered like the Stat enum");

const StatInfo &statInfo(Stat s)
{
    return kStats[statIndex(s)];
}

QStringView statCode(Stat s)
{
    return statInfo(s).code;
}

QStringView statName(Stat s)
{
    return statInfo(s).nameFr;
}

std::optional<Stat> statFromCode(QStringView code)
{
    for (const auto &info : kStats)
        if (info.code == code)
            return info.stat;
    return std::nullopt;
}

} // namespace cyred
