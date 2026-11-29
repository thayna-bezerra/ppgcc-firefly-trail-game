#include "Fireflies.hpp"

#include "Global.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <string>

namespace {
sf::Color tint(FireflyColor color)
{
    if (color == FireflyColor::Blue)
        return sf::Color(70, 130, 255);
    return sf::Color(40, 200, 40);
}

// --------------------------------------------------
Vector2D tileToWorld(const Vector2D& tile)
{
    return Vector2D((tile.x + 0.5f) * TILE_SIZE, (tile.y + 0.5f) * TILE_SIZE);
}
Vector2D worldToTile(const Vector2D& world)
{
    return Vector2D(world.x / TILE_SIZE - 0.5f, world.y / TILE_SIZE - 0.5f);
}

}

// --------------------------------------------------
// cerebro- se esta seguindo, segue a fila, senao se esta triste, vai ate o irmao senao fica parado
Fireflies::Fireflies()
    : m_brain(Selector(
          Sequence(Condition("Following"), Action("FollowQueue")),
          Sequence(Condition("Sad"), Action("GoToSibling")),
          Action("Stay")))
{
}

// --------------------------------------------------
// sortear tiles livres para posicao inicial dos vagalumes
bool Fireflies::init(const TileMap& map, const std::vector<std::pair<int, int>>& avoid, unsigned seed)
{
    m_map = &map;
    m_pathFind = std::make_unique<PathFind>(map.data(), map.width(), map.height());

    std::vector<std::pair<int, int>> candidates;
    for (int row = 0; row < map.height(); ++row)
    {
        for (int col = 0; col < map.width(); ++col)
        {
            if (map.isWall(col, row))
                continue;

            bool far = true;
            for (const auto& a : avoid)
            {
                const float dx = static_cast<float>(col - a.first);
                const float dy = static_cast<float>(row - a.second);
                if (std::sqrt(dx * dx + dy * dy) < AVOID_RADIUS)
                    far = false;
            }

            if (far) 
                candidates.emplace_back(col, row);
        }
    }

    if (candidates.size() < static_cast<std::size_t>(COUNT))
        return false;

    ///  embaralhar inicio da lista
    std::mt19937 gen(seed);
    for (std::size_t k = 0; k < static_cast<std::size_t>(COUNT); ++k)
    {
        const std::size_t j = k + gen() % (candidates.size() - k);
        std::swap(candidates[k], candidates[j]);
    }

    //  recriar lista 
    std::vector<Firefly> fresh(COUNT);
    items.swap(fresh);

    for (std::size_t k = 0; k < items.size(); ++k)
    {
        Firefly& f = items[k];
        f.color = (k % 2 == 0) ? FireflyColor::Blue : FireflyColor::Green;

        f.npc.sprite("firefly.png");
        f.npc.m_sprite.setColor(tint(f.color));
        f.npc.collision.halfExtents = Vector2D(0.45f, 0.45f);
        f.npc.body.position = Vector2D(static_cast<float>(candidates[k].first), static_cast<float>(candidates[k].second));
    }

    return true;
}

// --------------------------------------------------
void Fireflies::update(float deltaTime, const Vector2D& playerPos)
{
    if (m_map == nullptr || deltaTime <= 0.0f)
        return;

    const float dt = std::min(deltaTime, 0.05f);

    m_thinkClock += dt;
    if (m_thinkClock >= THINK_PERIOD)
    {
        m_thinkClock -= THINK_PERIOD;
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            if (items[i].state != FireflyState::Delivered)
                think(i);
        }
    }

    for (std::size_t i = 0; i < items.size(); ++i)
    {
        if (items[i].state == FireflyState::Following)
            follow(i, dt, playerPos);
        else if (items[i].state == FireflyState::Free)
            walk(i, dt);
    }
}

// --------------------------------------------------
// funçao que vai devolver o indice do vagalume irmao(mesma cor ) mais proximo 
int Fireflies::nearestSibling(std::size_t i) const
{
    int best = -1;
    float bestDist = 0.0f;

    for (std::size_t j = 0; j < items.size(); ++j)
    {
        if (j == i || items[j].state != FireflyState::Free || items[j].color != items[i].color)
            continue;

        const float d = (items[j].npc.body.position - items[i].npc.body.position).length();
        if (best == -1 || d < bestDist)
        {
            best = static_cast<int>(j);
            bestDist = d;
        }
    }

    return best;
}

// --------------------------------------------------
// funcao para decidir o que fazer >arvore de comportamento< e atualizar o caminho 
void Fireflies::think(std::size_t i)
{
    Firefly& f = items[i];

    //  triste ate que haja irmao a até 3 tiles distancia em linha reta
    const bool following = f.state == FireflyState::Following;
    const int nearest = following ? -1 : nearestSibling(i);
    f.sad = !following;
    if (nearest >= 0)
    {
        const float d = (items[nearest].npc.body.position - f.npc.body.position).length();
        f.sad = d > SIBLING_RADIUS;
    }

    // mantem o alvo enquanto anda, senao procura o irmao mais proximo
    const bool isMoving = f.next < f.path.size(); 
    const int sibling = (isMoving && f.target >= 0 && items[f.target].state == FireflyState::Free) ? f.target : nearest; 


    const BTContext context{{"Following", following ? 1 : 0}, {"Sad", f.sad ? 1 : 0}};
    const std::string command = m_brain.tick(context);

    if (command == "FollowQueue")
        return;

    if (command == "GoToSibling" && sibling >= 0)
    {
        const Vector2D& siblingPos = items[sibling].npc.body.position;
        const int goalCol = static_cast<int>(std::floor(siblingPos.x + 0.5f));
        const int goalRow = static_cast<int>(std::floor(siblingPos.y + 0.5f));

        if (isMoving && f.target == sibling && f.goalCol == goalCol && f.goalRow == goalRow)
            return;


        Vector2D from(std::round(f.npc.body.position.x), std::round(f.npc.body.position.y));
        if (isMoving)
            from = f.path[f.next];

        const std::vector<Vector2D> world = m_pathFind->findPath(
            tileToWorld(from),
            tileToWorld(Vector2D(static_cast<float>(goalCol), static_cast<float>(goalRow))));


        std::vector<Vector2D> path;
        if (isMoving)
            path.push_back(from);
        for (std::size_t k = 1; k < world.size(); ++k)  
            path.push_back(worldToTile(world[k]));

        f.path = path;
        f.next = 0;
        f.target = path.empty() ? -1 : sibling;
        f.goalCol = goalCol;
        f.goalRow = goalRow;
        f.sideSteps = 0;
    }
    else
    {
        // deixa so o prox tile do caminho e zera o alvo
        if (isMoving)
            f.path.resize(f.next + 1);
        f.target = -1;
    }
}

// --------------------------------------------------
// funcao para andar ate o proximo tile do caminho - perseguicao (pp - pn).normalized() * v)
void Fireflies::walk(std::size_t i, float deltaTime)
{
    Firefly& f = items[i];
    RigidBody2D& body = f.npc.body;

    if (f.next >= f.path.size()) /// sem caminho fica parado    
    {
        body.velocity = Vector2D(0.0f, 0.0f);
        return;
    }

    const Vector2D delta = f.path[f.next] - body.position;

    // cheguei
    if (delta.length() <= SPEED * deltaTime)
    {
        body.position = f.path[f.next];
        body.velocity = Vector2D(0.0f, 0.0f);
        ++f.next;

        if (f.next >= f.path.size())
        {
            f.path.clear();
            f.next = 0;
            f.target = -1;
            onStop(i);
        }
        return;
    }

    body.velocity = delta.normalized() * SPEED;
    body.acceleration = Vector2D(0.0f, 0.0f);
    body.integrate(deltaTime);
}

// --------------------------------------------------
bool Fireflies::crowded(std::size_t i, const Vector2D& where) const
{
    for (std::size_t j = 0; j < items.size(); ++j)
    {
        if (j != i && items[j].state != FireflyState::Delivered &&
            (items[j].npc.body.position - where).length() < OVERLAP_DIST)
            return true;
    }
    return false;
}

// funçao para ceder o lugar para outro vagalume ao parar e evitar sobreposicao
void Fireflies::onStop(std::size_t i)
{
    Firefly& f = items[i];
    if (f.sideSteps >= MAX_SIDESTEPS)
        return;

    // so cede quem encontra o outro ja parado ou quem tem o indice maior
    const Vector2D here = f.npc.body.position;
    bool mustYield = false;
    for (std::size_t j = 0; j < items.size(); ++j)
    {
        if (j != i && items[j].state != FireflyState::Delivered &&
            (items[j].npc.body.position - here).length() < OVERLAP_DIST &&
            (items[j].path.empty() || j < i))
            mustYield = true; //cede o lugar para o outro vagalume
    }
    if (!mustYield)
        return;

    const int dc[4] = {1, -1, 0, 0};
    const int dr[4] = {0, 0, 1, -1};
    const int col = static_cast<int>(std::round(here.x));
    const int row = static_cast<int>(std::round(here.y));

    for (int d = 0; d < 4; ++d)
    {
        const int c = col + dc[d];
        const int r = row + dr[d];

        if (c < 0 || r < 0 || c >= m_map->width() || r >= m_map->height())
            continue;
        if (m_map->isWall(c, r))
            continue;

        const Vector2D candidate(static_cast<float>(c), static_cast<float>(r));
        if (crowded(i, candidate))
            continue;

        f.path.assign(1, candidate);
        f.next = 0;
        ++f.sideSteps;
        return;
    }
}

// --------------------------------------------------
// funcao para andar atras do da frente
void Fireflies::follow(std::size_t i, float deltaTime, const Vector2D& playerPos)
{
    Firefly& f = items[i];
    RigidBody2D& body = f.npc.body;

    const Vector2D leaderPos = (f.leader < 0) ? playerPos : items[f.leader].npc.body.position;
    const Vector2D delta = leaderPos - body.position;

    // fica parado se perto o bastante
    if (delta.length() <= FOLLOW_DIST)
    {
        body.velocity = Vector2D(0.0f, 0.0f);
        return;
    }

    body.velocity = delta.normalized() * FOLLOW_SPEED;
    body.acceleration = Vector2D(0.0f, 0.0f);
    body.integrate(deltaTime);
}

int Fireflies::indexOfId(EntityId id) const
{
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        if (items[i].npc.id == id)
            return static_cast<int>(i);
    }
    return -1;
}

// --------------------------------------------------
// funcao para capturar e o vagalume livre entrar no fim da fila de seguidores
bool Fireflies::capture(std::size_t i)
{
    if (i >= items.size() || items[i].state != FireflyState::Free)
        return false;

    Firefly& f = items[i];
    f.state = FireflyState::Following;
    f.leader = m_queue.empty() ? -1 : m_queue.back();
    f.path.clear();
    f.next = 0;
    f.target = -1;
    f.sideSteps = 0;
    f.npc.body.velocity = Vector2D(0.0f, 0.0f);

    m_queue.push_back(static_cast<int>(i));
    return true;
}

// --------------------------------------------------
// funcao para entregar todos os vagalumes e esvaziar a fila
int Fireflies::deliver()
{
    const int count = static_cast<int>(m_queue.size());

    for (int index : m_queue)
    {
        items[index].state = FireflyState::Delivered;
        items[index].npc.active = false;
    }
    m_queue.clear();

    return count;
}

int Fireflies::followerCount() const
{
    return static_cast<int>(m_queue.size());
}
