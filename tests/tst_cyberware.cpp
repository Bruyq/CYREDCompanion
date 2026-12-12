#include "core/Character.h"
#include "core/CyberwareCatalog.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QTest>

using namespace cyred;
using namespace Qt::StringLiterals;

namespace {
std::size_t section(QStringView key) { return *cyberSectionIndexFromKey(key); }
} // namespace

class TestCyberware : public QObject
{
    Q_OBJECT

private slots:
    void catalogue()
    {
        QCOMPARE(kCyberSectionCount, std::size_t(12));
        const QList<std::pair<QString, int>> expected{
            {u"Kit cyberaudio"_s, 3},         {u"Cyberœil droit"_s, 3},         {u"Cyberœil gauche"_s, 3},
            {u"Cyberbras droit"_s, 4},        {u"Cyberbras gauche"_s, 4},       {u"Câblage neural"_s, 5},
            {u"Cyberjambe droite"_s, 3},      {u"Cyberjambe gauche"_s, 3},      {u"Cyberimplants internes"_s, 7},
            {u"Cyberimplants externes"_s, 7}, {u"Cyberfashion"_s, 7},           {u"Cyborgimplants"_s, 7},
        };
        for (std::size_t i = 0; i < kCyberSectionCount; ++i) {
            QCOMPARE(cyberSectionInfo(i).nameFr.toString(), expected[qsizetype(i)].first);
            QCOMPARE(cyberSectionInfo(i).slotCount, expected[qsizetype(i)].second);
            QCOMPARE(cyberSectionIndexFromKey(cyberSectionInfo(i).key), std::optional<std::size_t>(i));
        }
        QVERIFY(!cyberSectionIndexFromKey(u"tail"));
    }

    void defaults()
    {
        const Character c(u"V"_s);
        for (std::size_t i = 0; i < kCyberSectionCount; ++i) {
            QVERIFY(!c.cyberSectionActive(i));
            QVERIFY(c.implants(i).isEmpty());
        }
        QCOMPARE(c.totalHumanityLoss(), 0);
    }

    void implantsNeedActiveSection()
    {
        Character c(u"V"_s);
        const std::size_t arm = section(u"right_cyberarm");
        QCOMPARE(c.addImplant(arm, u"Lance-grappin"_s, 7), -1);
        QVERIFY(c.implants(arm).isEmpty());

        QVERIFY(c.setCyberSectionActive(arm, true));
        QCOMPARE(c.addImplant(arm, u"Lance-grappin"_s, 7, u"30 m"_s), 0);
        QCOMPARE(c.implants(arm), (QList<Implant>{{u"Lance-grappin"_s, 7, u"30 m"_s}}));
    }

    void slotsAreLimited()
    {
        Character c(u"V"_s);
        const std::size_t arm = section(u"left_cyberarm"); // 4 slots
        c.setCyberSectionActive(arm, true);
        for (int i = 0; i < 4; ++i)
            QCOMPARE(c.addImplant(arm, u"I%1"_s.arg(i), 1), qsizetype(i));
        QCOMPARE(c.addImplant(arm, u"Trop"_s, 1), -1);
        QCOMPARE(c.implants(arm).size(), 4);
    }

    void humanityLossClampedAndSummed()
    {
        Character c(u"V"_s);
        const std::size_t eye = section(u"right_cybereye");
        const std::size_t neural = section(u"neural_link");
        c.setCyberSectionActive(eye, true);
        c.setCyberSectionActive(neural, true);
        c.addImplant(eye, u"Vision nocturne"_s, 2);
        c.addImplant(eye, u"Trop"_s, 250);
        c.addImplant(neural, u"Négatif"_s, -4);
        c.addImplant(neural, u"Sandevistan"_s, 7);
        QCOMPARE(c.implants(eye)[1].humanityLoss, Character::kMaxHumanityLoss);
        QCOMPARE(c.implants(neural)[0].humanityLoss, 0);
        QCOMPARE(c.totalHumanityLoss(), 2 + 100 + 0 + 7);
    }

    void deactivationRefusedWhileNotEmpty()
    {
        Character c(u"V"_s);
        const std::size_t audio = section(u"cyberaudio");
        c.setCyberSectionActive(audio, true);
        c.addImplant(audio, u"Amplificateur"_s, 3);
        QVERIFY(!c.setCyberSectionActive(audio, false));
        QVERIFY(c.cyberSectionActive(audio));

        c.removeImplant(audio, 5); // no-op
        c.removeImplant(audio, -1);
        QCOMPARE(c.implants(audio).size(), 1);
        c.removeImplant(audio, 0);
        QVERIFY(c.setCyberSectionActive(audio, false));
        QVERIFY(!c.cyberSectionActive(audio));
    }

    void removalKeepsOrder()
    {
        Character c(u"V"_s);
        const std::size_t internal = section(u"internal");
        c.setCyberSectionActive(internal, true);
        c.addImplant(internal, u"A"_s, 1);
        c.addImplant(internal, u"B"_s, 2);
        c.addImplant(internal, u"C"_s, 3);
        c.removeImplant(internal, 1);
        QCOMPARE(c.implants(internal), (QList<Implant>{{u"A"_s, 1, {}}, {u"C"_s, 3, {}}}));
    }

    void jsonRoundTrip()
    {
        Character c(u"V"_s);
        const std::size_t arm = section(u"right_cyberarm");
        const std::size_t fashion = section(u"fashionware");
        c.setCyberSectionActive(arm, true);
        c.setCyberSectionActive(fashion, true);
        c.addImplant(arm, u"Lance-grappin"_s, 7, u"30 m\nTraction"_s);
        c.addImplant(arm, u"Arme dissimulée"_s, 3);

        const QJsonObject json = c.toJson();
        const QJsonObject cyberware = json.value(u"cyberware").toObject();
        QCOMPARE(cyberware.size(), 12); // every section is written
        const QJsonObject armJson = cyberware.value(u"right_cyberarm").toObject();
        QCOMPARE(armJson.value(u"active").toBool(), true);
        QCOMPARE(armJson.value(u"implants").toArray().first().toObject(),
                 (QJsonObject{{u"name"_s, u"Lance-grappin"_s}, {u"humanityLoss"_s, 7},
                              {u"description"_s, u"30 m\nTraction"_s}}));
        QCOMPARE(cyberware.value(u"cyberaudio").toObject(),
                 (QJsonObject{{u"active"_s, false}, {u"implants"_s, QJsonArray{}}}));

        const Character loaded = Character::fromJson(json);
        for (std::size_t i = 0; i < kCyberSectionCount; ++i) {
            QCOMPARE(loaded.cyberSectionActive(i), c.cyberSectionActive(i));
            QCOMPARE(loaded.implants(i), c.implants(i));
        }
        QCOMPARE(loaded.totalHumanityLoss(), 10);
    }

    void tolerantLoading()
    {
        const QJsonObject json{
            {u"cyberware"_s, QJsonObject{
                // Implants in an inactive section: the section becomes active.
                {u"left_cybereye"_s, QJsonObject{{u"active"_s, false},
                                                 {u"implants"_s, QJsonArray{QJsonObject{{u"name"_s, u"Zoom"_s}}}}}},
                // 4 implants for 3 slots: the extra one is dropped; out-of-range loss clamped.
                {u"right_cyberleg"_s, QJsonObject{{u"active"_s, true}, {u"implants"_s, QJsonArray{
                    QJsonObject{{u"name"_s, u"A"_s}, {u"humanityLoss"_s, 500}},
                    QJsonObject{{u"name"_s, u"B"_s}, {u"humanityLoss"_s, -3}},
                    u"garbage"_s,
                    QJsonObject{{u"name"_s, u"C"_s}, {u"humanityLoss"_s, 2.6}},
                    QJsonObject{{u"name"_s, u"D"_s}}}}}},
                {u"tail"_s, QJsonObject{{u"active"_s, true}}},
                {u"borgware"_s, u"garbage"_s},
            }},
        };
        const Character c = Character::fromJson(json);
        const std::size_t eye = section(u"left_cybereye");
        const std::size_t leg = section(u"right_cyberleg");
        QVERIFY(c.cyberSectionActive(eye));
        QCOMPARE(c.implants(eye), (QList<Implant>{{u"Zoom"_s, 0, {}}}));
        QVERIFY(c.cyberSectionActive(leg));
        QCOMPARE(c.implants(leg), (QList<Implant>{{u"A"_s, 100, {}}, {u"B"_s, 0, {}}, {u"C"_s, 3, {}}}));
        QVERIFY(!c.cyberSectionActive(section(u"borgware")));

        // A file without "cyberware" (older v4): everything inactive.
        const Character empty = Character::fromJson(QJsonObject{{u"name"_s, u"Old"_s}});
        for (std::size_t i = 0; i < kCyberSectionCount; ++i)
            QVERIFY(!empty.cyberSectionActive(i));
    }
};

QTEST_APPLESS_MAIN(TestCyberware)
#include "tst_cyberware.moc"
