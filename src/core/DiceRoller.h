#pragma once

#include <QList>

#include <functional>
#include <optional>

namespace cyred {

struct D10Roll {
    int first = 1;            // 1..10
    std::optional<int> bonus; // present if first == 10
    std::optional<int> malus; // present if first == 1
    int value() const { return first + bonus.value_or(0) - malus.value_or(0); }
};

// Rolls 1d10 with Cyberpunk RED critical rules: a 10 adds one extra d10,
// a 1 subtracts one extra d10; the extra die is never rerolled.
class DiceRoller
{
public:
    using Source = std::function<int()>; // must return 1..10 (d10) or 1..6 (d6)

    DiceRoller();
    explicit DiceRoller(Source d10Source, Source d6Source = &DiceRoller::defaultD6Source);

    D10Roll roll();
    // Rolls `count` d6 (no critical rule); returns each die in order.
    QList<int> rollD6(int count);

    static int defaultSource();
    static int defaultD6Source();

private:
    Source m_source;
    Source m_d6Source;
};

} // namespace cyred
