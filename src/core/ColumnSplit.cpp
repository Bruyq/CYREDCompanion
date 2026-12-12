#include "core/ColumnSplit.h"

#include <algorithm>
#include <climits>
#include <cstddef>

namespace cyred {

namespace {
struct Best {
    int tallest = INT_MAX;
    int gap = INT_MAX;
    std::vector<std::size_t> starts; // start index of each column
};

// Recursively chooses the start of each column after the first.
void search(std::span<const int> heights, const std::vector<int> &prefix, int columns,
            std::vector<std::size_t> &starts, Best &best)
{
    const std::size_t n = heights.size();
    if (static_cast<int>(starts.size()) == columns) {
        int tallest = INT_MIN;
        int shortest = INT_MAX;
        for (std::size_t c = 0; c < starts.size(); ++c) {
            const std::size_t end = c + 1 < starts.size() ? starts[c + 1] : n;
            const int h = prefix[end] - prefix[starts[c]];
            tallest = std::max(tallest, h);
            shortest = std::min(shortest, h);
        }
        const int gap = tallest - shortest;
        if (tallest < best.tallest || (tallest == best.tallest && gap < best.gap))
            best = Best{tallest, gap, starts};
        return;
    }
    // Leave at least one section for each remaining column.
    const std::size_t remainingColumns = static_cast<std::size_t>(columns) - starts.size();
    for (std::size_t s = starts.back() + 1; s + remainingColumns <= n; ++s) {
        starts.push_back(s);
        search(heights, prefix, columns, starts, best);
        starts.pop_back();
    }
}
} // namespace

std::vector<int> splitIntoColumns(std::span<const int> heights, int columns)
{
    const std::size_t n = heights.size();
    std::vector<int> result(n, 0);
    if (n == 0 || columns <= 1)
        return result;

    if (n <= static_cast<std::size_t>(columns)) {
        for (std::size_t i = 0; i < n; ++i)
            result[i] = static_cast<int>(i);
        return result;
    }

    std::vector<int> prefix(n + 1, 0);
    for (std::size_t i = 0; i < n; ++i)
        prefix[i + 1] = prefix[i] + std::max(0, heights[i]);

    Best best;
    std::vector<std::size_t> starts{0};
    search(heights, prefix, columns, starts, best);

    for (std::size_t c = 0; c < best.starts.size(); ++c) {
        const std::size_t end = c + 1 < best.starts.size() ? best.starts[c + 1] : n;
        for (std::size_t i = best.starts[c]; i < end; ++i)
            result[i] = static_cast<int>(c);
    }
    return result;
}

} // namespace cyred
