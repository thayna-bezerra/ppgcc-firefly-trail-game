#include "Missions.hpp"

#include <utility>

// --------------------------------------------------
// as metas somam 5 verdes e 5 azuis (todos os vagalumes)
Missions::Missions()
    : m_list{{FireflyColor::Green, 3, 0},
             {FireflyColor::Blue, 3, 0},
             {FireflyColor::Green, 2, 0},
             {FireflyColor::Blue, 2, 0}}
{
}

Missions::Missions(std::vector<Mission> list)
    : m_list(std::move(list))
{
}

bool Missions::finished() const
{
    return m_current >= m_list.size();
}

/// somente pode capturar a cor da missao atual e enquanto faltar vagalume para a meta
bool Missions::canCapture(FireflyColor color, int queued) const
{
    if (finished())
        return false;

    const Mission& m = m_list[m_current];
    return m.color == color && m.done + queued < m.goal;
}

// --------------------------------------------------
void Missions::delivered(int count)
{
    if (finished())
        return;

    m_list[m_current].done += count;
    if (m_list[m_current].done >= m_list[m_current].goal)
        ++m_current;
}


// --------------------------------------------------
std::string Missions::text(int queued) const
{
    if (finished())
        return "VITÓRIA! Todas as missões cumpridas!!";

    const Mission& m = m_list[m_current];
    const std::string color = (m.color == FireflyColor::Blue) ? "azuis" : "verdes";

    return "Missão " + std::to_string(m_current + 1) + "/" + std::to_string(m_list.size()) +
           ": leve " + std::to_string(m.goal) + " vagalumes " + color + " à lâmpada (" +
           std::to_string(m.done) + "/" + std::to_string(m.goal) + ")    Seguindo: " +
           std::to_string(queued);
}
