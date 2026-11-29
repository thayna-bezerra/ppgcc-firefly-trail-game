#pragma once

#include "BehaviorTree.hpp"
#include "CollisionManager.hpp"
#include "NPC.hpp"
#include "PathFind.hpp"
#include "TileMap.hpp"
#include "Vector2D.hpp"

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

enum class FireflyColor { Blue, Green };
enum class FireflyState { Free, Following, Delivered };

struct Firefly {
    NPC npc;
    FireflyColor color{FireflyColor::Blue};
    FireflyState state{FireflyState::Free};
    int leader{-1};
    bool sad{false};
    int target{-1};
    int goalCol{-1};
    int goalRow{-1};
    int sideSteps{0};
    std::vector<Vector2D> path;
    std::size_t next{0};
};

class Fireflies {
public:
    static constexpr int   COUNT         = 10;
    static constexpr float SIBLING_RADIUS = 3.0f;
    static constexpr float SPEED         = 2.0f;
    static constexpr float THINK_PERIOD  = 0.5f;
    static constexpr float OVERLAP_DIST  = 0.5f;
    static constexpr int   MAX_SIDESTEPS = 3;
    static constexpr float AVOID_RADIUS  = 3.0f;
    static constexpr float FOLLOW_SPEED  = 4.0f;
    static constexpr float FOLLOW_DIST   = 1.0f;

    Fireflies();

    bool init(const TileMap& map, const std::vector<std::pair<int, int>>& avoid, unsigned seed);
    void update(float deltaTime, const Vector2D& playerPos);

    int  indexOfId(EntityId id) const;
    bool capture(std::size_t i);
    int  deliver();
    int  followerCount() const;

    std::vector<Firefly> items;

private:
    const TileMap* m_map{nullptr};
    std::unique_ptr<PathFind> m_pathFind;
    BehaviorTree m_brain;
    float m_thinkClock{0.0f};
    std::vector<int> m_queue;

    void think(std::size_t i);
    void walk(std::size_t i, float deltaTime);
    void follow(std::size_t i, float deltaTime, const Vector2D& playerPos);
    void onStop(std::size_t i);
    int  nearestSibling(std::size_t i) const;
    bool crowded(std::size_t i, const Vector2D& where) const;
};
