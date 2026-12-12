#include "core/Character.h"
#include "core/DiceRoller.h"
#include "core/SkillCatalog.h"
#include "core/WeaponAttack.h"
#include "core/WeaponCatalog.h"

#include <QTest>

using namespace cyred;
using namespace Qt::StringLiterals;

namespace {
std::size_t weapon(QStringView key) { return *weaponIndexFromKey(key); }
const WeaponInfo &info(QStringView key) { return weaponInfo(weapon(key)); }

// Hit bands of `bands`, as indices.
QList<std::size_t> hitBands(const QList<WeaponAttack::BandResult> &bands)
{
    QList<std::size_t> hits;
    for (const auto &b : bands)
        if (b.hit)
            hits.append(b.band);
    return hits;
}
} // namespace

class TestWeapons : public QObject
{
    Q_OBJECT

private slots:
    void catalogue()
    {
        int melee = 0;
        int ranged = 0;
        for (std::size_t i = 0; i < kWeaponCount; ++i) {
            const WeaponInfo &w = weaponInfo(i);
            QVERIFY(skillIndexFromKey(w.skillKey).has_value());
            QCOMPARE(weaponIndexFromKey(w.key), std::optional<std::size_t>(i));
            if (w.category == WeaponCategory::Melee) {
                ++melee;
                QCOMPARE(w.stat, Stat::DEX);
                QCOMPARE(w.skillKey, u"melee_weapon");
                QVERIFY(!w.range);
                QCOMPARE(w.magazine, 0);
            } else {
                ++ranged;
                QCOMPARE(w.stat, Stat::REF);
                QVERIFY(w.range);
            }
        }
        QCOMPARE(melee, 12);
        QCOMPARE(ranged, 11);
        // Melee weapons are listed first.
        QCOMPARE(weaponInfo(0).category, WeaponCategory::Melee);
        QCOMPARE(weaponInfo(11).category, WeaponCategory::Melee);
        QCOMPARE(weaponInfo(12).category, WeaponCategory::Ranged);
        QVERIFY(!weaponIndexFromKey(u"laser_cannon"));

        QCOMPARE(info(u"heavy_pistol").magazine, 8);
        QCOMPARE(info(u"heavy_pistol").damageDice, 3);
        QCOMPARE(info(u"bow").magazine, 0);
        QCOMPARE(info(u"smg").autofireCap, 3);
        QCOMPARE(info(u"assault_rifle").autofireCap, 4);
        QVERIFY(info(u"shotgun").shell);
        QVERIFY(info(u"rocket_launcher").explosive);

        QCOMPARE(availableModes(weapon(u"medium_pistol")), QList<WeaponMode>{WeaponMode::Normal});
        QCOMPARE(availableModes(weapon(u"smg")),
                 (QList<WeaponMode>{WeaponMode::Normal, WeaponMode::Autofire, WeaponMode::Suppressive}));
        QCOMPARE(availableModes(weapon(u"shotgun")), (QList<WeaponMode>{WeaponMode::Normal, WeaponMode::Shell}));
        QCOMPARE(rangeBandLabel(2), u"13–25 m"_s);
    }

    void rangeTables()
    {
        constexpr int X = kOutOfRange;
        using Dv = std::array<int, kRangeBandCount>;
        QCOMPARE(info(u"heavy_pistol").range->dv, (Dv{13, 15, 20, 25, 30, 30, X, X}));
        QCOMPARE(info(u"smg").range->dv, (Dv{15, 13, 15, 20, 25, 25, 30, X}));
        QCOMPARE(info(u"shotgun").range->dv, (Dv{13, 15, 20, 25, 30, 35, X, X}));
        QCOMPARE(info(u"assault_rifle").range->dv, (Dv{17, 16, 15, 13, 15, 20, 25, 30}));
        QCOMPARE(info(u"sniper_rifle").range->dv, (Dv{30, 25, 25, 20, 15, 16, 17, 20}));
        QCOMPARE(info(u"bow").range->dv, (Dv{15, 13, 15, 17, 20, 22, X, X}));
        QCOMPARE(info(u"grenade_launcher").range->dv, (Dv{16, 15, 15, 17, 20, 22, 25, X}));
        QCOMPARE(info(u"rocket_launcher").range->dv, (Dv{17, 16, 15, 15, 20, 20, 25, 30}));
        QCOMPARE(info(u"heavy_smg").autofireRange->dv, (Dv{20, 17, 20, 25, 30, X, X, X}));
        QCOMPARE(info(u"assault_rifle").autofireRange->dv, (Dv{22, 20, 17, 20, 25, X, X, X}));
    }

    void rangeBands()
    {
        // Assault rifle, total 16: 13–25, 26–50, 51–100.
        const auto ar = WeaponAttack::evaluateRanges(*info(u"assault_rifle").range, 16);
        QCOMPARE(ar.size(), 8);
        QCOMPARE(hitBands(ar), (QList<std::size_t>{2, 3, 4}));

        // Equal to the DV: missed.
        const auto pistol = WeaponAttack::evaluateRanges(*info(u"heavy_pistol").range, 13);
        QVERIFY(hitBands(pistol).isEmpty());
        QCOMPARE(hitBands(WeaponAttack::evaluateRanges(*info(u"heavy_pistol").range, 14)),
                 QList<std::size_t>{0});

        // Out-of-range bands excluded, "beyond" limit.
        QCOMPARE(pistol.size(), 6);
        QCOMPARE(WeaponAttack::lastInRangeMeters(*info(u"heavy_pistol").range), std::optional<int>(200));
        QCOMPARE(WeaponAttack::lastInRangeMeters(*info(u"smg").range), std::optional<int>(400));
        QCOMPARE(WeaponAttack::lastInRangeMeters(*info(u"smg").autofireRange), std::optional<int>(100));
        QVERIFY(!WeaponAttack::lastInRangeMeters(*info(u"assault_rifle").range));
        QVERIFY(!WeaponAttack::lastInRangeMeters(*info(u"sniper_rifle").range));

        // Nothing hit.
        QVERIFY(hitBands(WeaponAttack::evaluateRanges(*info(u"sniper_rifle").range, 5)).isEmpty());
    }

    void autofire()
    {
        // min(total - DV, cap)
        const auto smg = WeaponAttack::evaluateRanges(*info(u"smg").autofireRange, 18, 3);
        QCOMPARE(hitBands(smg), QList<std::size_t>{1});
        QCOMPARE(smg[1].multiplier, 1);
        const auto smgHigh = WeaponAttack::evaluateRanges(*info(u"smg").autofireRange, 30, 3);
        QCOMPARE(smgHigh[0].multiplier, 3); // 30 - 20 = 10, capped at 3
        QCOMPARE(smgHigh[2].multiplier, 3);
        QCOMPARE(smgHigh[3].multiplier, 3); // 30 - 25 = 5 → 3
        QVERIFY(!smgHigh[4].hit);           // 30 vs 30
        const auto ar = WeaponAttack::evaluateRanges(*info(u"assault_rifle").autofireRange, 30, 4);
        QCOMPARE(ar[0].multiplier, 4); // 30 - 22 = 8 → 4
        QCOMPARE(ar[4].multiplier, 4); // 30 - 25 = 5 → 4
        const auto arLow = WeaponAttack::evaluateRanges(*info(u"assault_rifle").autofireRange, 19, 4);
        QCOMPARE(arLow[2].multiplier, 2);

        QCOMPARE(WeaponAttack::ammoCost(WeaponMode::Autofire), 10);
        QCOMPARE(WeaponAttack::ammoCost(WeaponMode::Suppressive), 10);
        QCOMPARE(WeaponAttack::ammoCost(WeaponMode::Normal), 1);
        QCOMPARE(WeaponAttack::ammoCost(WeaponMode::Shell), 1);
        QVERIFY(!WeaponAttack::hasEnoughAmmo(info(u"smg"), 9, WeaponMode::Autofire));
        QVERIFY(WeaponAttack::hasEnoughAmmo(info(u"smg"), 10, WeaponMode::Autofire));
        QVERIFY(WeaponAttack::hasEnoughAmmo(info(u"smg"), 9, WeaponMode::Normal));
        QCOMPARE(WeaponAttack::attackSkillIndex(weapon(u"smg"), WeaponMode::Autofire), *skillIndexFromKey(u"autofire"));
        QCOMPARE(WeaponAttack::attackSkillIndex(weapon(u"smg"), WeaponMode::Normal), *skillIndexFromKey(u"handgun"));

        Character c(u"Test"_s);
        const qsizetype pos = c.addWeapon(u"smg");
        c.setWeaponAmmo(pos, 9);
        QVERIFY(!c.consumeAmmo(pos, 10));
        QCOMPARE(c.weapons()[pos].ammo, 9);
        c.reloadWeapon(pos);
        QVERIFY(c.consumeAmmo(pos, 10));
        QCOMPARE(c.weapons()[pos].ammo, 20);
    }

    void aim()
    {
        QVERIFY(WeaponAttack::canAim(WeaponMode::Normal));
        QVERIFY(!WeaponAttack::canAim(WeaponMode::Autofire));
        QVERIFY(!WeaponAttack::canAim(WeaponMode::Suppressive));
        QVERIFY(!WeaponAttack::canAim(WeaponMode::Shell));
        QCOMPARE(WeaponAttack::kAimPenalty, 8);
    }

    void ammo()
    {
        Character c(u"Test"_s);
        QCOMPARE(c.addWeapon(u"unknown"), qsizetype(-1));
        const qsizetype pistol = c.addWeapon(u"heavy_pistol");
        QCOMPARE(c.weapons()[pistol].ammo, 8); // full magazine
        for (int i = 0; i < 8; ++i)
            QVERIFY(c.consumeAmmo(pistol, 1));
        QCOMPARE(c.weapons()[pistol].ammo, 0);
        QVERIFY(!c.consumeAmmo(pistol, 1)); // empty
        QVERIFY(!WeaponAttack::hasEnoughAmmo(info(u"heavy_pistol"), 0, WeaponMode::Normal));
        c.reloadWeapon(pistol);
        QCOMPARE(c.weapons()[pistol].ammo, 8);

        c.setWeaponAmmo(pistol, 99);
        QCOMPARE(c.weapons()[pistol].ammo, 8);
        c.setWeaponAmmo(pistol, -3);
        QCOMPARE(c.weapons()[pistol].ammo, 0);

        // The bow and melee weapons spend nothing.
        const qsizetype bow = c.addWeapon(u"bow");
        QVERIFY(c.consumeAmmo(bow, 1));
        QCOMPARE(c.weapons()[bow].ammo, 0);
        QVERIFY(WeaponAttack::hasEnoughAmmo(info(u"bow"), 0, WeaponMode::Normal));
        const qsizetype knife = c.addWeapon(u"light_melee_cut");
        QVERIFY(c.consumeAmmo(knife, 1));

        // Several copies, each with its own counter; removal keeps the order.
        const qsizetype second = c.addWeapon(u"heavy_pistol");
        QVERIFY(c.consumeAmmo(second, 1));
        QCOMPARE(c.weapons()[pistol].ammo, 0);
        QCOMPARE(c.weapons()[second].ammo, 7);
        c.removeWeapon(bow);
        QCOMPARE(c.weapons().size(), 3);
        QCOMPARE(c.weapons()[1].typeId, u"light_melee_cut"_s);
        QCOMPARE(c.weapons()[2].typeId, u"heavy_pistol"_s);
        c.removeWeapon(42); // no-op
        QCOMPARE(c.weapons().size(), 3);
    }

    void damageDice()
    {
        QCOMPARE(WeaponAttack::damageDiceCount(info(u"heavy_pistol"), WeaponMode::Normal), 3);
        QCOMPARE(WeaponAttack::damageDiceCount(info(u"assault_rifle"), WeaponMode::Autofire), 2);
        QCOMPARE(WeaponAttack::damageDiceCount(info(u"shotgun"), WeaponMode::Shell), 3);
        QCOMPARE(WeaponAttack::damageDiceCount(info(u"shotgun"), WeaponMode::Normal), 5);
        QVERIFY(!WeaponAttack::dealsDamage(WeaponMode::Suppressive));

        QVERIFY(WeaponAttack::isCriticalInjury({6, 6, 1}));
        QVERIFY(WeaponAttack::isCriticalInjury({6, 6}));
        QVERIFY(WeaponAttack::isCriticalInjury({6, 6, 6}));
        QVERIFY(!WeaponAttack::isCriticalInjury({6, 5, 1}));
        QVERIFY(!WeaponAttack::isCriticalInjury({}));
    }

    void rollD6()
    {
        int next = 0;
        const QList<int> script{4, 6, 2};
        DiceRoller roller([] { return 5; }, [&] { return script[next++]; });
        QCOMPARE(roller.rollD6(3), script);
        QCOMPARE(next, 3);

        DiceRoller real;
        for (int i = 0; i < 2000; ++i)
            for (const int d : real.rollD6(1))
                QVERIFY(d >= 1 && d <= 6);
    }
};

QTEST_APPLESS_MAIN(TestWeapons)
#include "tst_weapons.moc"
