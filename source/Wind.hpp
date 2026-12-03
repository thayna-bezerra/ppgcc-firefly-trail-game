#pragma once

#include "TileMap.hpp"
#include "Vector2D.hpp"

#include <utility>
#include <vector>

class Wind {
public:
    static constexpr float RADIUS       = 4.0f;
    static constexpr float ACCEL        = 6.0f;
    static constexpr float FRICTION     = 6.0f;

    void init(int col, int row);

    bool contains(const Vector2D& position) const;
    Vector2D direction(const Vector2D& position) const;
    std::vector<std::pair<int, int>> tiles(const TileMap& map) const;

private:
    Vector2D m_center;
};
