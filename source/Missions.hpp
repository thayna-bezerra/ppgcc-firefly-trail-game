#pragma once

#include "Fireflies.hpp"

#include <cstddef>
#include <string>
#include <vector>

struct Mission {
    FireflyColor color;
    int goal;
    int done;
};

class Missions {
public:
    Missions();

    bool finished() const;
    bool canCapture(FireflyColor color, int queued) const;
    void delivered(int count);
    std::string text(int queued) const;

private:
    std::vector<Mission> m_list;
    std::size_t m_current{0};
};
