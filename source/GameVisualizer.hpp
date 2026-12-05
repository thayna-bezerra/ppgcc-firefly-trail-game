#pragma once

#include "NPC.hpp"
#include "TileMap.hpp"
#include "Vector2D.hpp"

#include <SFML/Graphics.hpp>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

/**
 * @brief Displays a Dungeon2D/TileMap scenario using SFML, 
 *    and displays NPC objects.
 *
 * The class deliberately exposes no SFML objects to its users.  A TileMap
 * cell is displayed as a TILE_SIZE x TILE_SIZE square.
 *
 * The class relies on the tilemap matrix to display walls.
 *
 * The position of a NPC is given by body.position in tile coordinates, 
 *   and a NPC has the same size of a tile.
 *
 * The camera is fixed: the view has the size of the whole map, so the SFML
 * scales it down to fit inside the window.
 *
 * Navigation is continuous: while an arrow key is held down, the player moves
 * at PLAYER_SPEED tiles per second.  A move is accepted only when the four
 * corners of the player's box (half side PLAYER_HALF) stay off wall tiles.
 * The x and y axes are tried separately, so the player slides along walls.
 *
 * The variables m_centerX and m_centerY hold the position of the player (the
 *  centre of its box, not of the view), in tile units.
 */
class GameVisualizer {
public:

    static constexpr float PLAYER_SPEED = 4.0f;
    static constexpr float PLAYER_HALF  = 0.4f;

    float m_centerX{0.0f}, m_centerY{0.0f};

    int m_lives{3};
    int m_points{0};
    std::string m_missionLine;

    [[nodiscard]] std::string scoreboardText() const;

    std::vector<std::pair<int, int>> m_highlightTiles;

    using UpdateFunction = void (*)(float deltaTime, sf::Event event);
    UpdateFunction m_updateFunction{nullptr};

    explicit GameVisualizer(TileMap* tileMap);

    /// The pointed-to NPCs must be alive while this object is used.
    void registerNPC(NPC* the_npc);
    std::vector<NPC*> m_npc;

    bool init(unsigned widthPixels, unsigned heightPixels);

    /// Initial player position, in TileMap coordinates. If the cell is a wall or
    /// outside the map, the position is left unchanged.
    void setInitialCenter(int col, int row);
   
    void moveCenter(const Vector2D& direction, float deltaTime);
    void pushCenter(const Vector2D& displacement);

    void setBackgroundColor(std::uint8_t r, std::uint8_t g, std::uint8_t b);
    void setWallColor(std::uint8_t r, std::uint8_t g, std::uint8_t b);
    void setUpdateFunction(UpdateFunction function);

    /// Runs the event/render loop until the window is closed (or Esc is pressed).
    void run();

private:
    TileMap* m_tileMap;
    sf::RenderWindow m_window;
    sf::View m_view;

    sf::Font m_font;
    sf::Text m_scoreText;
    sf::Text m_missionText;

    sf::Color m_backgroundColor{sf::Color::White};
    sf::Color m_wallColor{139, 69, 19};

    void handleEvent(const sf::Event& event);
    [[nodiscard]] Vector2D arrowDirection() const;
    [[nodiscard]] bool hitsWall(float x, float y) const;
    void tryMoveCenter(float deltaX, float deltaY);
    void render();
};
