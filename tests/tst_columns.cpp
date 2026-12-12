#include "core/ColumnSplit.h"
#include "core/SkillCatalog.h"

#include <QTest>

#include <algorithm>
#include <vector>

using namespace cyred;

namespace {
// Heights of the catalogue sections without sub-skills: 1 title + 1 per skill.
std::vector<int> catalogueHeights()
{
    std::vector<int> heights;
    for (const auto &category : kSkillCategories) {
        int h = 1;
        for (const auto &skill : kSkills)
            if (skill.category == category.category)
                ++h;
        heights.push_back(h);
    }
    return heights;
}

void checkSplit(const std::vector<int> &heights, int columns = 3)
{
    const std::vector<int> col = splitIntoColumns(heights, columns);
    QCOMPARE(col.size(), heights.size());

    // Catalogue order is kept column by column (and a section is never split,
    // since each section has exactly one column index).
    for (std::size_t i = 0; i + 1 < col.size(); ++i) {
        QVERIFY(col[i] <= col[i + 1]);
        QVERIFY(col[i + 1] - col[i] <= 1);
    }
    for (int c : col)
        QVERIFY(c >= 0 && c < columns);

    std::vector<int> totals(static_cast<std::size_t>(columns), 0);
    std::vector<int> counts(static_cast<std::size_t>(columns), 0);
    for (std::size_t i = 0; i < col.size(); ++i) {
        totals[static_cast<std::size_t>(col[i])] += heights[i];
        ++counts[static_cast<std::size_t>(col[i])];
    }
    if (heights.size() >= static_cast<std::size_t>(columns)) {
        for (int n : counts)
            QVERIFY2(n > 0, "a column is empty");
        const auto [lo, hi] = std::minmax_element(totals.begin(), totals.end());
        const int biggest = *std::max_element(heights.begin(), heights.end());
        QVERIFY2(*hi - *lo <= biggest, "columns are not balanced");
    }
}
} // namespace

class TestColumns : public QObject
{
    Q_OBJECT

private slots:
    void catalogue()
    {
        const auto heights = catalogueHeights();
        QCOMPARE(heights.size(), std::size_t(9));
        checkSplit(heights);
    }

    void catalogueWithSubSkills()
    {
        auto heights = catalogueHeights();
        heights[3] += 6; // Éducation with several languages / sciences
        checkSplit(heights);
        heights[5] += 4; // Représentation with instruments
        checkSplit(heights);
    }

    void equalSections()
    {
        const std::vector<int> heights(9, 4);
        checkSplit(heights);
        const auto col = splitIntoColumns(heights);
        QCOMPARE(std::count(col.begin(), col.end(), 0), 3);
        QCOMPARE(std::count(col.begin(), col.end(), 1), 3);
        QCOMPARE(std::count(col.begin(), col.end(), 2), 3);
    }

    void oneHugeSection()
    {
        checkSplit({30, 2, 2, 2, 2});
        checkSplit({2, 2, 30, 2, 2});
        checkSplit({2, 2, 2, 2, 30});
    }

    void exactlyThree()
    {
        const std::vector<int> heights{5, 1, 9};
        checkSplit(heights);
        QCOMPARE(splitIntoColumns(heights), (std::vector<int>{0, 1, 2}));
    }

    void fewerThanColumns()
    {
        QCOMPARE(splitIntoColumns(std::vector<int>{}), std::vector<int>{});
        QCOMPARE(splitIntoColumns(std::vector<int>{4}), std::vector<int>{0});
        QCOMPARE(splitIntoColumns(std::vector<int>{4, 2}), (std::vector<int>{0, 1}));
    }

    void manyRandomLike()
    {
        // Deterministic pseudo-random cases.
        unsigned seed = 12345;
        for (int round = 0; round < 200; ++round) {
            std::vector<int> heights;
            const int n = 3 + static_cast<int>(seed % 10);
            for (int i = 0; i < n; ++i) {
                seed = seed * 1103515245u + 12345u;
                heights.push_back(1 + static_cast<int>((seed >> 16) % 15));
            }
            checkSplit(heights);
        }
    }
};

QTEST_APPLESS_MAIN(TestColumns)
#include "tst_columns.moc"
