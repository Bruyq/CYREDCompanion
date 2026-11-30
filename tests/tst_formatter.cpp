#include "core/RollFormatter.h"
#include "core/SkillCatalog.h"
#include "core/WeaponCatalog.h"

#include <QTest>

using namespace cyred;
using namespace Qt::StringLiterals;

namespace {
D10Roll normal(int v) { return D10Roll{v, std::nullopt, std::nullopt}; }
D10Roll crit(int b) { return D10Roll{10, b, std::nullopt}; }
D10Roll fumble(int m) { return D10Roll{1, std::nullopt, m}; }

std::size_t autofire() { return *skillIndexFromKey(u"autofire"); }
} // namespace

class TestFormatter : public QObject
{
    Q_OBJECT

private slots:
    void skill_data()
    {
        QTest::addColumn<int>("first");
        QTest::addColumn<int>("second");
        QTest::addColumn<QString>("expected");
        QTest::newRow("normal") << 6 << 0
            << u"Résultat pour la compétence Tir automatique : 6(1d10) + 4(REF) + 2(Niveau compétence) = 12"_s;
        QTest::newRow("10") << 10 << 3
            << u"Résultat pour la compétence Tir automatique : 10(1d10) + 3(1d10) + 4(REF) + 2(Niveau compétence) = 19"_s;
        QTest::newRow("1") << 1 << 5
            << u"Résultat pour la compétence Tir automatique : 1(1d10) - 5(1d10) + 4(REF) + 2(Niveau compétence) = 2"_s;
    }
    void skill()
    {
        QFETCH(int, first);
        QFETCH(int, second);
        QFETCH(QString, expected);
        const D10Roll roll = first == 10 ? crit(second) : first == 1 ? fumble(second) : normal(first);
        QCOMPARE(RollFormatter::skill(autofire(), 4, 2, roll).text(), expected);
    }

    void roleAbility_data()
    {
        QTest::addColumn<int>("first");
        QTest::addColumn<int>("second");
        QTest::addColumn<QString>("expected");
        QTest::newRow("normal") << 4 << 0 << u"Résultat de Charisme irrésistible(Rockeur) : 4(1d10) + 4(Rang) = 8"_s;
        QTest::newRow("10") << 10 << 3 << u"Résultat de Charisme irrésistible(Rockeur) : 10(1d10) + 3(1d10) + 4(Rang) = 17"_s;
        QTest::newRow("1") << 1 << 5 << u"Résultat de Charisme irrésistible(Rockeur) : 1(1d10) - 5(1d10) + 4(Rang) = 0"_s;
    }
    void roleAbility()
    {
        QFETCH(int, first);
        QFETCH(int, second);
        QFETCH(QString, expected);
        const D10Roll roll = first == 10 ? crit(second) : first == 1 ? fumble(second) : normal(first);
        QCOMPARE(RollFormatter::roleAbility(RoleId::Rockerboy, 4, roll).text(), expected);
    }

    void initiative_data()
    {
        QTest::addColumn<int>("first");
        QTest::addColumn<int>("second");
        QTest::addColumn<QString>("expected");
        QTest::newRow("normal") << 9 << 0 << u"Initiative : 9(1d10) + 4(REF) = 13"_s;
        QTest::newRow("10") << 10 << 3 << u"Initiative : 10(1d10) + 3(1d10) + 4(REF) = 17"_s;
        QTest::newRow("1") << 1 << 5 << u"Initiative : 1(1d10) - 5(1d10) + 4(REF) = 0"_s;
    }
    void initiative()
    {
        QFETCH(int, first);
        QFETCH(int, second);
        QFETCH(QString, expected);
        const D10Roll roll = first == 10 ? crit(second) : first == 1 ? fumble(second) : normal(first);
        QCOMPARE(RollFormatter::initiative(4, roll).text(), expected);
    }

    void subSkill_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<int>("first");
        QTest::addColumn<int>("second");
        QTest::addColumn<QString>("expected");
        QTest::newRow("named normal") << u"Japonais"_s << 6 << 0
            << u"Résultat pour la compétence Langue (Japonais) : 6(1d10) + 5(INT) + 3(Niveau compétence) = 14"_s;
        QTest::newRow("named 10") << u"Japonais"_s << 10 << 3
            << u"Résultat pour la compétence Langue (Japonais) : 10(1d10) + 3(1d10) + 5(INT) + 3(Niveau compétence) = 21"_s;
        QTest::newRow("named 1") << u"Japonais"_s << 1 << 5
            << u"Résultat pour la compétence Langue (Japonais) : 1(1d10) - 5(1d10) + 5(INT) + 3(Niveau compétence) = 4"_s;
        QTest::newRow("unnamed normal") << QString() << 6 << 0
            << u"Résultat pour la compétence Langue (sans nom) : 6(1d10) + 5(INT) + 3(Niveau compétence) = 14"_s;
        QTest::newRow("unnamed 10") << u"   "_s << 10 << 3
            << u"Résultat pour la compétence Langue (sans nom) : 10(1d10) + 3(1d10) + 5(INT) + 3(Niveau compétence) = 21"_s;
        QTest::newRow("unnamed 1") << QString() << 1 << 5
            << u"Résultat pour la compétence Langue (sans nom) : 1(1d10) - 5(1d10) + 5(INT) + 3(Niveau compétence) = 4"_s;
    }
    void subSkill()
    {
        QFETCH(QString, name);
        QFETCH(int, first);
        QFETCH(int, second);
        QFETCH(QString, expected);
        const D10Roll roll = first == 10 ? crit(second) : first == 1 ? fumble(second) : normal(first);
        QCOMPARE(RollFormatter::subSkill(*skillIndexFromKey(u"language"), name, 5, 3, roll).text(), expected);
    }

    void subSkillUsesParentStat()
    {
        const RollText r = RollFormatter::subSkill(*skillIndexFromKey(u"play_instrument"), u"Guitare"_s,
                                                   4, 2, normal(6));
        QCOMPARE(r.text(),
                 u"Résultat pour la compétence Jouer d'un instrument (Guitare) : 6(1d10) + 4(TECH) + 2(Niveau compétence) = 12"_s);
        QCOMPARE(r.title, u"Jet de compétence"_s);
        QCOMPARE(RollFormatter::subSkill(*skillIndexFromKey(u"local_expert"), u"Watson"_s, 1, 1, normal(1 + 1)).text(),
                 u"Résultat pour la compétence Expert local (Watson) : 2(1d10) + 1(INT) + 1(Niveau compétence) = 4"_s);
    }

    void negativeTotalShownAsIs()
    {
        QCOMPARE(RollFormatter::initiative(0, fumble(8)).text(), u"Initiative : 1(1d10) - 8(1d10) + 0(REF) = -7"_s);
    }

    void htmlBoldsTotal()
    {
        const RollText t = RollFormatter::initiative(4, normal(9));
        QCOMPARE(t.html(), u"Initiative : 9(1d10) + 4(REF) = <b>13</b>"_s);
        QCOMPARE(t.title, u"Initiative"_s);
    }

    void meleeAttack_data()
    {
        QTest::addColumn<int>("first");
        QTest::addColumn<int>("second");
        QTest::addColumn<bool>("aimed");
        QTest::addColumn<QString>("expected");
        QTest::newRow("normal") << 6 << 0 << false
            << u"Attaque avec Arme de mêlée moyenne : 6(1d10) + 5(DEX) + 3(Arme de mêlée) = 14\n"
               u"Le défenseur oppose DEX + Esquive + 1d10 (l'attaque touche si 14 est strictement supérieur)."_s;
        QTest::newRow("aimed") << 6 << 0 << true
            << u"Attaque avec Arme de mêlée moyenne : 6(1d10) + 5(DEX) + 3(Arme de mêlée) - 8(Visée) = 6\n"
               u"Le défenseur oppose DEX + Esquive + 1d10 (l'attaque touche si 6 est strictement supérieur).\n"
               u"Tir visé : une seule attaque ce tour (tête, objet tenu ou jambe)."_s;
        QTest::newRow("10") << 10 << 4 << false
            << u"Attaque avec Arme de mêlée moyenne : 10(1d10) + 4(1d10) + 5(DEX) + 3(Arme de mêlée) = 22\n"
               u"Le défenseur oppose DEX + Esquive + 1d10 (l'attaque touche si 22 est strictement supérieur)."_s;
        QTest::newRow("1") << 1 << 7 << false
            << u"Attaque avec Arme de mêlée moyenne : 1(1d10) - 7(1d10) + 5(DEX) + 3(Arme de mêlée) = 2\n"
               u"Le défenseur oppose DEX + Esquive + 1d10 (l'attaque touche si 2 est strictement supérieur)."_s;
    }
    void meleeAttack()
    {
        QFETCH(int, first);
        QFETCH(int, second);
        QFETCH(bool, aimed);
        QFETCH(QString, expected);
        const D10Roll roll = first == 10 ? crit(second) : first == 1 ? fumble(second) : normal(first);
        const RollText r = RollFormatter::weaponAttack(*weaponIndexFromKey(u"medium_melee"), WeaponMode::Normal,
                                                       5, 3, roll, aimed);
        QCOMPARE(r.fullText(), expected);
        QCOMPARE(r.title, u"Attaque"_s);
    }

    void rangedAttack_data()
    {
        QTest::addColumn<QString>("weapon");
        QTest::addColumn<int>("mode");
        QTest::addColumn<int>("first");
        QTest::addColumn<int>("second");
        QTest::addColumn<int>("level");
        QTest::addColumn<bool>("aimed");
        QTest::addColumn<QString>("expected");
        const int normalMode = static_cast<int>(WeaponMode::Normal);
        const QString dodge = u"Un défenseur avec REF 8 ou plus peut esquiver (DEX + Esquive + 1d10) au lieu du DV."_s;

        QTest::newRow("assault rifle") << u"assault_rifle"_s << normalMode << 7 << 0 << 3 << false
            << u"Attaque avec Fusil d'assaut : 7(1d10) + 6(REF) + 3(Arme d'épaule) = 16\n"
               u"Portées touchées : 13–25 m (DV 15), 26–50 m (DV 13), 51–100 m (DV 15)\n"
               u"Portées manquées : 0–6 m (DV 17), 7–12 m (DV 16), 101–200 m (DV 20), 201–400 m (DV 25), 401–800 m (DV 30)\n"_s
               + dodge;
        QTest::newRow("pistol aimed, 10") << u"heavy_pistol"_s << normalMode << 10 << 2 << 4 << true
            << u"Attaque avec Pistolet lourd : 10(1d10) + 2(1d10) + 6(REF) + 4(Arme de poing) - 8(Visée) = 14\n"
               u"Portées touchées : 0–6 m (DV 13)\n"
               u"Portées manquées : 7–12 m (DV 15), 13–25 m (DV 20), 26–50 m (DV 25), 51–100 m (DV 30), 101–200 m (DV 30)\n"
               u"Hors de portée au-delà de 200 m.\n"
               u"Tir visé : une seule attaque ce tour (tête, objet tenu ou jambe).\n"_s
               + dodge;
        QTest::newRow("pistol, 1, nothing hit") << u"heavy_pistol"_s << normalMode << 1 << 5 << 4 << false
            << u"Attaque avec Pistolet lourd : 1(1d10) - 5(1d10) + 6(REF) + 4(Arme de poing) = 6\n"
               u"Portées touchées : aucune\n"
               u"Portées manquées : 0–6 m (DV 13), 7–12 m (DV 15), 13–25 m (DV 20), 26–50 m (DV 25), 51–100 m (DV 30), 101–200 m (DV 30)\n"
               u"Hors de portée au-delà de 200 m.\n"_s
               + dodge;
        QTest::newRow("rocket launcher") << u"rocket_launcher"_s << normalMode << 9 << 0 << 2 << false
            << u"Attaque avec Lance-roquettes : 9(1d10) + 6(REF) + 2(Armes lourdes) = 17\n"
               u"Portées touchées : 7–12 m (DV 16), 13–25 m (DV 15), 26–50 m (DV 15)\n"
               u"Portées manquées : 0–6 m (DV 17), 51–100 m (DV 20), 101–200 m (DV 20), 201–400 m (DV 25), 401–800 m (DV 30)\n"
               u"Explosion : zone de 10 m × 10 m autour du point d'impact.\n"_s
               + dodge;
        QTest::newRow("autofire, aim ignored") << u"smg"_s << static_cast<int>(WeaponMode::Autofire) << 8 << 0 << 4 << true
            << u"Tir automatique avec Pistolet-mitrailleur : 8(1d10) + 6(REF) + 4(Tir automatique) = 18\n"
               u"Portées touchées : 7–12 m (DV 17, multiplicateur ×1)\n"
               u"Portées manquées : 0–6 m (DV 20), 13–25 m (DV 20), 26–50 m (DV 25), 51–100 m (DV 30)\n"
               u"Hors de portée au-delà de 100 m."_s;
        QTest::newRow("suppressive") << u"assault_rifle"_s << static_cast<int>(WeaponMode::Suppressive) << 5 << 0 << 4 << false
            << u"Tir de suppression avec Fusil d'assaut : 5(1d10) + 6(REF) + 4(Tir automatique) = 15\n"
               u"Chaque cible à pied, à découvert, à 25 m ou moins et en ligne de vue fait WILL + Concentration + 1d10 contre 15.\n"
               u"En cas d'échec, elle doit utiliser sa prochaine action de mouvement pour se mettre à couvert."_s;
        QTest::newRow("shell hit") << u"shotgun"_s << static_cast<int>(WeaponMode::Shell) << 5 << 0 << 4 << false
            << u"Cartouche de chevrotine avec Fusil à pompe : 5(1d10) + 6(REF) + 4(Arme d'épaule) = 15\n"
               u"Touche (DV 13) : toutes les cibles visibles à 6 m ou moins devant vous subissent 3d6 (un seul jet pour toutes)."_s;
        QTest::newRow("shell miss") << u"shotgun"_s << static_cast<int>(WeaponMode::Shell) << 3 << 0 << 4 << false
            << u"Cartouche de chevrotine avec Fusil à pompe : 3(1d10) + 6(REF) + 4(Arme d'épaule) = 13\n"
               u"Manqué (DV 13)."_s;
    }
    void rangedAttack()
    {
        QFETCH(QString, weapon);
        QFETCH(int, mode);
        QFETCH(int, first);
        QFETCH(int, second);
        QFETCH(int, level);
        QFETCH(bool, aimed);
        QFETCH(QString, expected);
        const D10Roll roll = first == 10 ? crit(second) : first == 1 ? fumble(second) : normal(first);
        QCOMPARE(RollFormatter::weaponAttack(*weaponIndexFromKey(weapon), static_cast<WeaponMode>(mode), 6, level,
                                             roll, aimed).fullText(),
                 expected);
    }

    void weaponDamage_data()
    {
        QTest::addColumn<QString>("weapon");
        QTest::addColumn<int>("mode");
        QTest::addColumn<QList<int>>("dice");
        QTest::addColumn<QString>("expected");
        const int normalMode = static_cast<int>(WeaponMode::Normal);
        const QString critical =
            u"Blessure critique ! +5 dégâts bonus (appliqués directement aux PV, sans tenir compte de l'armure)."_s;
        const QString melee = u"Les armes de mêlée ignorent la moitié de la protection (SP) de l'armure."_s;

        QTest::newRow("normal") << u"heavy_pistol"_s << normalMode << QList<int>{4, 6, 2}
            << u"Dégâts de Pistolet lourd : 4 + 6 + 2 (3d6) = 12"_s;
        QTest::newRow("critical") << u"heavy_pistol"_s << normalMode << QList<int>{6, 6, 2}
            << u"Dégâts de Pistolet lourd : 6 + 6 + 2 (3d6) = 14\n"_s + critical;
        QTest::newRow("melee") << u"light_melee"_s << normalMode << QList<int>{5}
            << u"Dégâts de Arme de mêlée légère : 5 (1d6) = 5\n"_s + melee;
        QTest::newRow("autofire") << u"assault_rifle"_s << static_cast<int>(WeaponMode::Autofire) << QList<int>{3, 5}
            << u"Dégâts de Fusil d'assaut (tir automatique) : 3 + 5 (2d6) = 8\n"
               u"×1 = 8, ×2 = 16, ×3 = 24, ×4 = 32 (utilisez le multiplicateur indiqué par l'attaque)"_s;
        QTest::newRow("autofire critical") << u"smg"_s << static_cast<int>(WeaponMode::Autofire) << QList<int>{6, 6}
            << u"Dégâts de Pistolet-mitrailleur (tir automatique) : 6 + 6 (2d6) = 12\n"
               u"×1 = 12, ×2 = 24, ×3 = 36 (utilisez le multiplicateur indiqué par l'attaque)\n"_s + critical;
        QTest::newRow("shell") << u"shotgun"_s << static_cast<int>(WeaponMode::Shell) << QList<int>{1, 2, 3}
            << u"Dégâts de Fusil à pompe (cartouche de chevrotine) : 1 + 2 + 3 (3d6) = 6"_s;
    }
    void weaponDamage()
    {
        QFETCH(QString, weapon);
        QFETCH(int, mode);
        QFETCH(QList<int>, dice);
        QFETCH(QString, expected);
        const RollText r = RollFormatter::weaponDamage(*weaponIndexFromKey(weapon), static_cast<WeaponMode>(mode), dice);
        QCOMPARE(r.fullText(), expected);
        QCOMPARE(r.title, u"Dégâts"_s);
    }

    void htmlShowsDetailLines()
    {
        const RollText t = RollFormatter::weaponDamage(*weaponIndexFromKey(u"heavy_pistol"), WeaponMode::Normal, {6, 6, 1});
        QVERIFY(t.html().startsWith(u"Dégâts de Pistolet lourd : 6 + 6 + 1 (3d6) = <b>13</b><br>Blessure critique !"_s));
        QCOMPARE(t.text(), u"Dégâts de Pistolet lourd : 6 + 6 + 1 (3d6) = 13"_s);
    }
};

QTEST_APPLESS_MAIN(TestFormatter)
#include "tst_formatter.moc"
