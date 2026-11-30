#pragma once

#include "core/Stat.h"

#include <QStringView>

#include <array>
#include <cstddef>
#include <optional>

namespace cyred {

enum class SkillCategory {
    Awareness, Body, Control, Education, Fighting, Performance, RangedWeapon, Social, Technique
};

struct SkillCategoryInfo {
    SkillCategory category;
    QStringView nameFr;
};

inline constexpr std::array<SkillCategoryInfo, 9> kSkillCategories{{
    {SkillCategory::Awareness,    u"Vigilance"},
    {SkillCategory::Body,         u"Corps"},
    {SkillCategory::Control,      u"Contrôle"},
    {SkillCategory::Education,    u"Éducation"},
    {SkillCategory::Fighting,     u"Combat"},
    {SkillCategory::Performance,  u"Représentation"},
    {SkillCategory::RangedWeapon, u"Tir"},
    {SkillCategory::Social,       u"Sociabilité"},
    {SkillCategory::Technique,    u"Technique"},
}};

struct SkillInfo {
    QStringView key;    // stable JSON identifier (English snake_case)
    QStringView nameFr; // display name
    QStringView nameEn;
    Stat stat;          // associated statistic
    SkillCategory category;
};

using SC = SkillCategory;

inline constexpr std::array<SkillInfo, 66> kSkills{{
    // Vigilance
    {u"concentration",             u"Concentration",                         u"Concentration",             Stat::WILL, SC::Awareness},
    {u"conceal_reveal_object",     u"Dissimulation / Révélation d'objet",    u"Conceal/Reveal Object",     Stat::INT,  SC::Awareness},
    {u"lip_reading",               u"Lecture sur les lèvres",                u"Lip Reading",               Stat::INT,  SC::Awareness},
    {u"perception",                u"Perception",                            u"Perception",                Stat::INT,  SC::Awareness},
    {u"tracking",                  u"Pistage",                               u"Tracking",                  Stat::INT,  SC::Awareness},
    // Corps
    {u"athletics",                 u"Athlétisme",                            u"Athletics",                 Stat::DEX,  SC::Body},
    {u"contortionist",             u"Contorsion",                            u"Contortionist",             Stat::DEX,  SC::Body},
    {u"dance",                     u"Danse",                                 u"Dance",                     Stat::DEX,  SC::Body},
    {u"endurance",                 u"Endurance",                             u"Endurance",                 Stat::WILL, SC::Body},
    {u"resist_torture_drugs",      u"Résistance à la torture / aux drogues", u"Resist Torture/Drugs",      Stat::WILL, SC::Body},
    {u"stealth",                   u"Discrétion",                            u"Stealth",                   Stat::DEX,  SC::Body},
    // Contrôle
    {u"drive_land_vehicle",        u"Conduite de véhicule terrestre",        u"Drive Land Vehicle",        Stat::REF,  SC::Control},
    {u"pilot_air_vehicle",         u"Pilotage de véhicule aérien",           u"Pilot Air Vehicle",         Stat::REF,  SC::Control},
    {u"pilot_sea_vehicle",         u"Pilotage de véhicule marin",            u"Pilot Sea Vehicle",         Stat::REF,  SC::Control},
    {u"riding",                    u"Équitation",                            u"Riding",                    Stat::REF,  SC::Control},
    // Éducation
    {u"accounting",                u"Comptabilité",                          u"Accounting",                Stat::INT,  SC::Education},
    {u"animal_handling",           u"Dressage",                              u"Animal Handling",           Stat::INT,  SC::Education},
    {u"bureaucracy",               u"Bureaucratie",                          u"Bureaucracy",               Stat::INT,  SC::Education},
    {u"business",                  u"Gestion d'affaires",                    u"Business",                  Stat::INT,  SC::Education},
    {u"composition",               u"Composition",                           u"Composition",               Stat::INT,  SC::Education},
    {u"criminology",               u"Criminologie",                          u"Criminology",               Stat::INT,  SC::Education},
    {u"cryptography",              u"Cryptographie",                         u"Cryptography",              Stat::INT,  SC::Education},
    {u"deduction",                 u"Déduction",                             u"Deduction",                 Stat::INT,  SC::Education},
    {u"education",                 u"Connaissance",                          u"Education",                 Stat::INT,  SC::Education},
    {u"gamble",                    u"Jeux de hasard",                        u"Gamble",                    Stat::INT,  SC::Education},
    {u"language",                  u"Langue",                                u"Language",                  Stat::INT,  SC::Education},
    {u"library_search",            u"Bibliothèque",                          u"Library Search",            Stat::INT,  SC::Education},
    {u"local_expert",              u"Expert local",                          u"Local Expert",              Stat::INT,  SC::Education},
    {u"science",                   u"Science",                               u"Science",                   Stat::INT,  SC::Education},
    {u"tactics",                   u"Tactique",                              u"Tactics",                   Stat::INT,  SC::Education},
    {u"wilderness_survival",       u"Survie en milieu hostile",              u"Wilderness Survival",       Stat::INT,  SC::Education},
    // Combat
    {u"brawling",                  u"Bagarre",                               u"Brawling",                  Stat::DEX,  SC::Fighting},
    {u"evasion",                   u"Esquive",                               u"Evasion",                   Stat::DEX,  SC::Fighting},
    {u"martial_arts",              u"Arts martiaux",                         u"Martial Arts",              Stat::DEX,  SC::Fighting},
    {u"melee_weapon",              u"Arme de mêlée",                         u"Melee Weapon",              Stat::DEX,  SC::Fighting},
    // Représentation
    {u"acting",                    u"Jeu d'acteur",                          u"Acting",                    Stat::COOL, SC::Performance},
    {u"play_instrument",           u"Instrument",                            u"Play Instrument",           Stat::TECH, SC::Performance},
    // Armes à distance
    {u"archery",                   u"Tir à l'arc",                           u"Archery",                   Stat::REF,  SC::RangedWeapon},
    {u"autofire",                  u"Tir automatique",                       u"Autofire",                  Stat::REF,  SC::RangedWeapon},
    {u"handgun",                   u"Pistolet",                              u"Handgun",                   Stat::REF,  SC::RangedWeapon},
    {u"heavy_weapons",             u"Armes lourdes",                         u"Heavy Weapons",             Stat::REF,  SC::RangedWeapon},
    {u"shoulder_arms",             u"Armes d'épaule",                        u"Shoulder Arms",             Stat::REF,  SC::RangedWeapon},
    // Social
    {u"bribery",                   u"Corruption",                            u"Bribery",                   Stat::COOL, SC::Social},
    {u"conversation",              u"Conversation",                          u"Conversation",              Stat::EMP,  SC::Social},
    {u"human_perception",          u"Perception humaine",                    u"Human Perception",          Stat::EMP,  SC::Social},
    {u"interrogation",             u"Interrogatoire",                        u"Interrogation",             Stat::COOL, SC::Social},
    {u"persuasion",                u"Persuasion",                            u"Persuasion",                Stat::COOL, SC::Social},
    {u"personal_grooming",         u"Look",                                  u"Personal Grooming",         Stat::COOL, SC::Social},
    {u"streetwise",                u"Connaissance de la rue",                u"Streetwise",                Stat::COOL, SC::Social},
    {u"trading",                   u"Négoce",                                u"Trading",                   Stat::COOL, SC::Social},
    {u"wardrobe_and_style",        u"Habillement et style",                  u"Wardrobe & Style",          Stat::COOL, SC::Social},
    // Technique
    {u"air_vehicle_tech",          u"Aerotech",                              u"Air Vehicle Tech",          Stat::TECH, SC::Technique},
    {u"basic_tech",                u"Basic Tech",                            u"Basic Tech",                Stat::TECH, SC::Technique},
    {u"cybertech",                 u"Cybertech",                             u"Cybertech",                 Stat::TECH, SC::Technique},
    {u"demolitions",               u"Explosifs",                             u"Demolitions",               Stat::TECH, SC::Technique},
    {u"electronics_security_tech", u"Sécurité électronique",                 u"Electronics/Security Tech", Stat::TECH, SC::Technique},
    {u"first_aid",                 u"Premiers secours",                      u"First Aid",                 Stat::TECH, SC::Technique},
    {u"forgery",                   u"Contrefaçon",                           u"Forgery",                   Stat::TECH, SC::Technique},
    {u"land_vehicle_tech",         u"Terratech",                             u"Land Vehicle Tech",         Stat::TECH, SC::Technique},
    {u"paint_draw_sculpt",         u"Arts plastiques",                       u"Paint/Draw/Sculpt",         Stat::TECH, SC::Technique},
    {u"paramedic",                 u"Assistance médicale",                   u"Paramedic",                 Stat::TECH, SC::Technique},
    {u"photography_film",          u"Photo et films",                        u"Photography/Film",          Stat::TECH, SC::Technique},
    {u"pick_lock",                 u"Crochetage",                            u"Pick Lock",                 Stat::TECH, SC::Technique},
    {u"pick_pocket",               u"Pickpocket",                            u"Pick Pocket",               Stat::TECH, SC::Technique},
    {u"sea_vehicle_tech",          u"Maritech",                              u"Sea Vehicle Tech",          Stat::TECH, SC::Technique},
    {u"weaponstech",               u"Armurerie",                             u"Weaponstech",               Stat::TECH, SC::Technique},
}};

inline constexpr std::size_t kSkillCount = kSkills.size();

// "Parent" skills have no level of their own: they hold an ordered list of
// named sub-skills (e.g. Langue → Japonais), each rolled with the parent's stat.
inline constexpr std::array<QStringView, 4> kParentSkillKeys{{
    u"language", u"science", u"local_expert", u"play_instrument",
}};

const SkillInfo &skillInfo(std::size_t index);
bool isParentSkill(std::size_t index);
QStringView skillCategoryName(SkillCategory c);
std::optional<std::size_t> skillIndexFromKey(QStringView key);

} // namespace cyred
