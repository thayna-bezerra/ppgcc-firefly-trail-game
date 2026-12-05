#include "GameVisualizer.hpp"

#include "Global.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

GameVisualizer::GameVisualizer(TileMap* tileMap)
    : m_tileMap(tileMap)
{
    if (m_tileMap == nullptr)
        throw std::invalid_argument("GameVisualizer: null tileMap");
}

void GameVisualizer::registerNPC(NPC* the_npc)
{
    if (the_npc == nullptr)
        return;

    for (NPC* npc : m_npc)
    {
        if (npc == the_npc)
            return;
    }

    m_npc.push_back(the_npc);
}

std::string GameVisualizer::scoreboardText() const
{
    return "VIDAS: " + std::to_string(m_lives) + "    PONTOS: " + std::to_string(m_points);
}

bool GameVisualizer::init(unsigned widthPixels, unsigned heightPixels)
{
    if (widthPixels == 0 || heightPixels == 0)
        return false;

    if (!m_font.loadFromFile("PatrickHand-Regular.ttf"))
    {
        std::cerr << "Erro: nao foi possivel carregar a fonte PatrickHand-Regular.ttf" << std::endl;
        return false;
    }

    m_scoreText.setFont(m_font);
    m_scoreText.setCharacterSize(32);
    m_scoreText.setFillColor(sf::Color::White);
    m_scoreText.setOutlineColor(sf::Color::Black);
    m_scoreText.setOutlineThickness(2.0f);
    m_scoreText.setPosition(20.0f, 14.0f);

    m_missionText.setFont(m_font);
    m_missionText.setCharacterSize(26);
    m_missionText.setFillColor(sf::Color::White);
    m_missionText.setOutlineColor(sf::Color::Black);
    m_missionText.setOutlineThickness(2.0f);
    m_missionText.setPosition(20.0f, 52.0f);

    m_window.create(sf::VideoMode(widthPixels, heightPixels), "Firefly Trail");
    if (!m_window.isOpen())
        return false;

    m_window.setFramerateLimit(60);

    const float mapWidth  = static_cast<float>(m_tileMap->width())  * TILE_SIZE;
    const float mapHeight = static_cast<float>(m_tileMap->height()) * TILE_SIZE;
    m_view.setSize(mapWidth, mapHeight);
    m_view.setCenter(mapWidth / 2.0f, mapHeight / 2.0f);
    m_window.setView(m_view);
    return true;
}

void GameVisualizer::setInitialCenter(int col, int row)
{
    if (col < 0 || row < 0 ||
        col >= m_tileMap->width() ||
        row >= m_tileMap->height())
        return;

    if (m_tileMap->isWall(col, row))
        return;

    m_centerX = static_cast<float>(col);
    m_centerY = static_cast<float>(row);
}

void GameVisualizer::setBackgroundColor(std::uint8_t r, std::uint8_t g, std::uint8_t b)
{
    m_backgroundColor = sf::Color(r, g, b);
}

void GameVisualizer::setWallColor(std::uint8_t r, std::uint8_t g, std::uint8_t b)
{
    m_wallColor = sf::Color(r, g, b);
}

void GameVisualizer::setUpdateFunction(UpdateFunction function)
{
    m_updateFunction = function;
}

void GameVisualizer::handleEvent(const sf::Event& event)
{
    if (event.type == sf::Event::Closed)
    {
        m_window.close();
        return;
    }

    if (event.type != sf::Event::KeyPressed)
        return;

    if (event.key.code == sf::Keyboard::Escape)
        m_window.close();
}

Vector2D GameVisualizer::arrowDirection() const
{
    Vector2D direction(0.0f, 0.0f);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left))  direction.x -= 1.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) direction.x += 1.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up))    direction.y -= 1.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down))  direction.y += 1.0f;
    return direction;
}

// --------------------------------------------------
bool GameVisualizer::hitsWall(float x, float y) const
{
    for (int sx = -1; sx <= 1; sx += 2)
    {
        for (int sy = -1; sy <= 1; sy += 2)
        {
            const int col = static_cast<int>(std::floor(x + sx * PLAYER_HALF + 0.5f));
            const int row = static_cast<int>(std::floor(y + sy * PLAYER_HALF + 0.5f));
            if (m_tileMap->isWall(col, row))
                return true;
        }
    }
    return false;
}

// --------------------------------------------------
void GameVisualizer::tryMoveCenter(float deltaX, float deltaY)
{
    const float newX = m_centerX + deltaX;
    const float newY = m_centerY + deltaY;

    if (hitsWall(newX, newY))
        return;

    m_centerX = newX;
    m_centerY = newY;
}

// --------------------------------------------------
void GameVisualizer::moveCenter(const Vector2D& direction, float deltaTime)
{
    if (deltaTime <= 0.0f || direction.length() <= EPSILON)
        return;

    const Vector2D step = direction.normalized() * (PLAYER_SPEED * std::min(deltaTime, 0.05f));
    tryMoveCenter(step.x, 0.0f);
    tryMoveCenter(0.0f, step.y);
}

// --------------------------------------------------
// empurrao de fora - vento
void GameVisualizer::pushCenter(const Vector2D& displacement)
{
    tryMoveCenter(displacement.x, 0.0f);
    tryMoveCenter(0.0f, displacement.y);
}

void GameVisualizer::render()
{
    m_window.clear(m_backgroundColor);

    sf::RectangleShape tile(sf::Vector2f(TILE_SIZE, TILE_SIZE));
    tile.setFillColor(m_wallColor);

    for (int row = 0; row < m_tileMap->height(); ++row)
    {
        for (int col = 0; col < m_tileMap->width(); ++col)
        {
            if (m_tileMap->at(col, row) == WALL_TILE)
            {
                tile.setPosition(static_cast<float>(col) * TILE_SIZE,
                                 static_cast<float>(row) * TILE_SIZE);
                m_window.draw(tile);
            }
        }
    }

    // desenho visual vento
    sf::RectangleShape highlight(sf::Vector2f(TILE_SIZE, TILE_SIZE));
    highlight.setFillColor(sf::Color(90, 150, 255, 80));
    for (const auto& t : m_highlightTiles)
    {
        highlight.setPosition(static_cast<float>(t.first) * TILE_SIZE,
                              static_cast<float>(t.second) * TILE_SIZE);
        m_window.draw(highlight);
    }

    for (NPC* npc : m_npc)
    {
        if (npc == nullptr || !npc->active)
            continue;

        npc->m_sprite.setPosition(
            npc->body.position.x * TILE_SIZE,
            npc->body.position.y * TILE_SIZE
        );

        m_window.draw(npc->m_sprite);
    }

    m_window.setView(m_window.getDefaultView());
    m_scoreText.setString(scoreboardText());
    m_window.draw(m_scoreText);
    m_missionText.setString(sf::String::fromUtf8(m_missionLine.begin(), m_missionLine.end()));
    m_window.draw(m_missionText);
    m_window.setView(m_view);

    m_window.display();
}

void GameVisualizer::run()
{
    if (!m_window.isOpen())
        return;

    sf::Clock clock;

    while (m_window.isOpen())
    {
        sf::Event event{};

        while (m_window.pollEvent(event))
            handleEvent(event);

        if (!m_window.isOpen())
            break;

        const float deltaTime = clock.restart().asSeconds();
        moveCenter(arrowDirection(), deltaTime);

        if (m_updateFunction != nullptr)
            m_updateFunction(deltaTime, event);

        render();
    }
}
