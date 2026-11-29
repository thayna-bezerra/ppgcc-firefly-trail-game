#pragma once

#include "BehaviorTree.hpp"
#include "NPC.hpp"
#include "TileMap.hpp"
#include "Vector2D.hpp"

#include <vector>

class Spider {
public:
    static constexpr float RANGE        = 7.0f;
    static constexpr float RELOAD_TIME  = 2.0f;
    static constexpr float BULLET_SPEED = 5.0f;
    static constexpr float BULLET_HALF  = 0.2f;
    static constexpr int   BULLETS      = 6;

    Spider();

    bool init(const TileMap& map, int col, int row);
    void update(float deltaTime, const Vector2D& playerPos);

    bool isBullet(EntityId id) const;
    void removeBullet(EntityId id);

    NPC npc;
    std::vector<NPC> bullets;

private:
    const TileMap* m_map{nullptr};
    BehaviorTree m_brain;
    float m_reload{RELOAD_TIME};

    void shoot(const Vector2D& playerPos);
    void moveBullets(float deltaTime);
};
