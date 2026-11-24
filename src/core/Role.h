#pragma once

#include <QStringView>

#include <array>
#include <cstddef>
#include <optional>

namespace cyred {

enum class RoleId { Rockerboy, Solo, Netrunner, Tech, Medtech, Media, Exec, Lawman, Fixer, Nomad };

struct RoleInfo {
    RoleId id;
    QStringView key;       // stable JSON identifier
    QStringView nameFr;
    QStringView nameEn;
    QStringView abilityFr; // role ability display name
    QStringView abilityEn;
};

// Single place where role / role-ability labels are defined.
inline constexpr std::array<RoleInfo, 10> kRoles{{
    {RoleId::Rockerboy, u"rockerboy", u"Rockeur",   u"Rockerboy", u"Charisme irrésistible", u"Charismatic Impact"},
    {RoleId::Solo,      u"solo",      u"Solo",      u"Solo",      u"Sens du combat",        u"Combat Awareness"},
    {RoleId::Netrunner, u"netrunner", u"Netrunner", u"Netrunner", u"Interface",             u"Interface"},
    {RoleId::Tech,      u"tech",      u"Techie",    u"Tech",      u"Bricoleur",             u"Maker"},
    {RoleId::Medtech,   u"medtech",   u"Medtech",   u"Medtech",   u"Médecine",              u"Medicine"},
    {RoleId::Media,     u"media",     u"Média",     u"Media",     u"Crédibilité",           u"Credibility"},
    {RoleId::Exec,      u"exec",      u"Corpo",     u"Exec",      u"Esprit d'équipe",       u"Teamwork"},
    {RoleId::Lawman,    u"lawman",    u"Flic",      u"Lawman",    u"Renforts",              u"Backup"},
    {RoleId::Fixer,     u"fixer",     u"Fixer",     u"Fixer",     u"Opérateur",             u"Operator"},
    {RoleId::Nomad,     u"nomad",     u"Nomade",    u"Nomad",     u"Moto",                  u"Moto"},
}};

constexpr std::size_t roleIndex(RoleId r) { return static_cast<std::size_t>(r); }

const RoleInfo &roleInfo(RoleId r);
std::optional<RoleId> roleFromKey(QStringView key);

} // namespace cyred
