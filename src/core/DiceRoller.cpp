#include "core/DiceRoller.h"

#include <QRandomGenerator>

#include <utility>

namespace cyred {

DiceRoller::DiceRoller()
    : m_source(&DiceRoller::defaultSource)
{
}

DiceRoller::DiceRoller(Source source)
    : m_source(std::move(source))
{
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
