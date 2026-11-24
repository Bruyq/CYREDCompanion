#include "core/Role.h"

namespace cyred {

static_assert([] {
    for (std::size_t i = 0; i < kRoles.size(); ++i)
        if (roleIndex(kRoles[i].id) != i)
            return false;
    return true;
}(), "kRoles must be ordered like the RoleId enum");

const RoleInfo &roleInfo(RoleId r)
{
    return kRoles[roleIndex(r)];
}

std::optional<RoleId> roleFromKey(QStringView key)
{
    for (const auto &info : kRoles)
        if (info.key == key)
            return info.id;
    return std::nullopt;
}

} // namespace cyred
