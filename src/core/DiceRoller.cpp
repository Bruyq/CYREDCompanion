#include "core/DiceRoller.h"

#include <QRandomGenerator>

#include <utility>

namespace cyred {

DiceRoller::DiceRoller()
    : m_source(&DiceRoller::defaultSource)
    , m_d6Source(&DiceRoller::defaultD6Source)
{
}

DiceRoller::DiceRoller(Source d10Source, Source d6Source)
    : m_source(std::move(d10Source))
    , m_d6Source(std::move(d6Source))
{
}

int DiceRoller::defaultD6Source()
{
    return QRandomGenerator::global()->bounded(1, 7);
}

QList<int> DiceRoller::rollD6(int count)
{
    QList<int> dice;
    for (int i = 0; i < count; ++i)
        dice.append(m_d6Source());
    return dice;
}

int DiceRoller::defaultSource()
{
    return QRandomGenerator::global()->bounded(1, 11);
}

D10Roll DiceRoller::roll()
{
    D10Roll r;
    r.first = m_source();
    if (r.first == 10)
        r.bonus = m_source();
    else if (r.first == 1)
        r.malus = m_source();
    return r;
}

} // namespace cyred
