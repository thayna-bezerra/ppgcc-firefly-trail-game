#include "Wind.hpp"
#include "Global.hpp"

// vento sopra para o meio
void Wind::init(int col, int row)
{
    m_center = Vector2D(static_cast<float>(col), static_cast<float>(row));
}

bool Wind::contains(const Vector2D& position) const
{
    return (position - m_center).length() <= RADIUS;
}

// --------------------------------------------------
// zero se ja esta no centro
Vector2D Wind::direction(const Vector2D& position) const
{
    const Vector2D delta = m_center - position;
    if (delta.length() <= EPSILON)
        return Vector2D(0.0f, 0.0f);
    return delta.normalized();
}

// --------------------------------------------------
// tiles livres dentro da regiao para desenhar
std::vector<std::pair<int, int>> Wind::tiles(const TileMap& map) const
{
    std::vector<std::pair<int, int>> result;
    for (int row = 0; row < map.height(); ++row)
    {
        for (int col = 0; col < map.width(); ++col)
        {
            if (!map.isWall(col, row) &&
                contains(Vector2D(static_cast<float>(col), static_cast<float>(row))))
                result.emplace_back(col, row);
        }
    }
    return result;
}
