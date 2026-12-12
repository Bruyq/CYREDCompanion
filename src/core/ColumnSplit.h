#pragma once

#include <span>
#include <vector>

namespace cyred {

// Distributes consecutive sections into `columns` columns, keeping their order
// and never splitting a section. `heights[i]` is the height of section i (in
// rows); the result gives the column index of each section (non-decreasing).
//
// Every contiguous split is tried; the one with the smallest tallest column
// wins, ties broken by the smallest gap between the tallest and shortest
// column. With at least `columns` sections, no column is left empty.
std::vector<int> splitIntoColumns(std::span<const int> heights, int columns = 3);

} // namespace cyred
