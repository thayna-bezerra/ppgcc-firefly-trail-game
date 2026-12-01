#include "Spider.hpp"
#include "Global.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>

// --------------------------------------------------
// cerebro- se esta no alcance e recarregada, atira, senao se no alcance mas recarregando, mira, senao fica parado
Spider::Spider()
    : m_brain(Selector(
          Sequence(Condition("PlayerInRange"), Condition("ReloadReady"), Action("Shoot")),
          Sequence(Condition("PlayerInRange"), Action("Aim")),
          Action("Stay")))
{
}

// --------------------------------------------------
bool Spider::init(const TileMap& map, int col, int row)
{
    if (col < 0 || row < 0 || col >= map.width() || row >= map.height() || map.isWall(col, row))
        return false;

    m_map = &map;

    npc.sprite("aranha.png");
    npc.collision.halfExtents = Vector2D(0.45f, 0.45f);
    npc.body.position = Vector2D(static_cast<float>(col), static_cast<float>(row));

    /// lista de balas
    std::vector<NPC> fresh(BULLETS);
    bullets.swap(fresh);
    for (NPC& b : bullets)
    {
        b.sprite("teia.png");
        b.collision.halfExtents = Vector2D(BULLET_HALF, BULLET_HALF);
        b.active = false;
    }

    return true;
}
void Spider::update(float deltaTime, const Vector2D& playerPos)
{
    if (m_map == nullptr || deltaTime <= 0.0f)
        return;

    const float dt = std::min(deltaTime, 0.05f);

    if (m_reload > 0.0f)
        m_reload -= dt;

    const bool inRange = (playerPos - npc.body.position).length() <= RANGE;
    const BTContext context{{"PlayerInRange", inRange ? 1 : 0},
                            {"ReloadReady", m_reload <= 0.0f ? 1 : 0}};
    const std::string command = m_brain.tick(context);


    if (command == "Shoot")
        shoot(playerPos);

    moveBullets(dt);
}

// --------------------------------------------------
//  direcao e calculada uma vez no momento do tiro
void Spider::shoot(const Vector2D& playerPos)
{
    const Vector2D delta = playerPos - npc.body.position;
    if (delta.length() <= EPSILON)
        return;

    for (std::size_t k = 0; k < bullets.size(); ++k)
    {
        NPC& b = bullets[k];
        if (b.active)
            continue;

        b.body.position = npc.body.position;
        b.body.velocity = delta.normalized() * BULLET_SPEED;
        b.body.acceleration = Vector2D(0.0f, 0.0f);
        b.active = true;
        m_reload = RELOAD_TIME;
        return;
    }
}


// --------------------------------------------------
void Spider::moveBullets(float deltaTime)
{
    for (std::size_t k = 0; k < bullets.size(); ++k)
    {
        NPC& b = bullets[k];
        if (!b.active)
            continue;

        b.body.integrate(deltaTime);

        const int col = static_cast<int>(std::floor(b.body.position.x + 0.5f));
        const int row = static_cast<int>(std::floor(b.body.position.y + 0.5f));

        if (col < 0 || row < 0 || col >= m_map->width() || row >= m_map->height() ||
            m_map->isWall(col, row))
            b.active = false;
    }
}


// --------------------------------------------------
bool Spider::isBullet(EntityId id) const
{
    for (const NPC& b : bullets)
    {
        if (b.id == id)
            return true;
    }
    return false;
}
void Spider::removeBullet(EntityId id)
{
    for (NPC& b : bullets)
    {
        if (b.id == id)
            b.active = false;
    }
}
