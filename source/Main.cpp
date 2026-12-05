

//
// Compilar (dentro de source/):
//   g++ -std=c++17 -Wno-misleading-indentation *.cpp -lsfml-system -lsfml-graphics -lsfml-window -o Jogo
//   ./Jogo



#include <algorithm>
#include <iostream>

#include "Global.hpp"
#include "Vector2D.hpp"
#include "Collision2D.hpp"
#include "RigidBody2D.hpp"
#include "TileMap.hpp"
#include "NPC.hpp"
#include "Entity.hpp"
#include "GameVisualizer.hpp"
#include "CollisionManager.hpp"
#include "Fireflies.hpp"
#include "Missions.hpp"
#include "Spider.hpp"
#include "Wind.hpp"

static const float COLLISION_HALF_EXTENT = 0.45f;
static const EntityId LAMP_ID = 101;
static const int LAMP_COL = 3;
static const int LAMP_ROW = 14;
static const EntityId SPIDER_ID = 102;
static const int SPIDER_COL = 12;
static const int SPIDER_ROW = 4;
static const float INVULNERABLE_TIME = 1.0f;
static const EntityId BATTERY_ID = 103;
static const int BATTERY_COL = 20;
static const int BATTERY_ROW = 14;
static const EntityId BATTERY2_ID = 104;
static const int BATTERY2_COL = 11;
static const int BATTERY2_ROW = 2;

NPC       Player;
TileMap   map;
GameVisualizer view (&map);
CollisionManager collisionManager;
Fireflies fireflies;
NPC       lamp;
Missions  missions;
Spider    spider;
float     invulnerable = 0.0f;
Wind      wind;
NPC       battery;
NPC       battery2;

static const unsigned FIREFLY_SEED = 2026;
//--------------------------------------------------------------

void UpdateInsideGameLoop (float deltaTime, sf::Event event) {
   (void) event;

   if (view.m_lives <= 0) {
       view.m_missionLine = "DERROTA! Fim de jogo.";
       return;
   }
   if (missions.finished ())
       return;

   if (invulnerable > 0.0f)
       invulnerable -= deltaTime;

   Player.body.position.x = view.m_centerX;
   Player.body.position.y = view.m_centerY;

   // vento-> forca resultante = vento (para a aranha) + atrito massa 1, entao forca = aceleracao
   if (deltaTime > 0.0f) {
       Vector2D pull (0.0f, 0.0f);
       if (wind.contains (Player.body.position))
           pull = wind.direction (Player.body.position) * Wind::ACCEL;
       Player.body.acceleration = pull - Player.body.velocity * Wind::FRICTION;

       const Vector2D before = Player.body.position;
       Player.body.integrate (std::min (deltaTime, 0.05f));
       view.pushCenter (Player.body.position - before);

       Player.body.position.x = view.m_centerX;
       Player.body.position.y = view.m_centerY;
   }

   fireflies.update (deltaTime, Player.body.position);
   spider.update (deltaTime, Player.body.position);

   for (const CollisionManager::Pair& p : collisionManager.collisions ()) {
       EntityId other;
       if (p.first == PLAYER_ID)
           other = p.second;
       else if (p.second == PLAYER_ID)
           other = p.first;
       else continue;

       if (other == LAMP_ID) {
           const int n = fireflies.deliver ();
           view.m_points += n;
           missions.delivered (n);
           continue;
       }

       if (other == BATTERY_ID || other == BATTERY2_ID) {
           ++view.m_lives;
           collisionManager.find (other)->active = false;
           continue;
       }

       //  dano
       if (other == SPIDER_ID || spider.isBullet (other)) {
           if (spider.isBullet (other))
               spider.removeBullet (other);
           if (invulnerable <= 0.0f) {
               --view.m_lives;
               invulnerable = INVULNERABLE_TIME;
           }
           continue;
       }

       const int index = fireflies.indexOfId (other);
       if (index >= 0 && missions.canCapture (fireflies.items[index].color, fireflies.followerCount ()))
           fireflies.capture (static_cast<std::size_t> (index));
   }

   Player.m_sprite.setColor (sf::Color (255, 255, 255, invulnerable > 0.0f ? 100 : 255));

   view.m_missionLine = missions.text (fireflies.followerCount ());
}

//--------------------------------------------------------------

int main () {

    
    
    if (!map.loadCSV ("maze.csv")) {
        std::cerr << "Erro: nao foi possivel carregar maze.csv" << std::endl;
        return 1;
    }

    Player.sprite ("um-quadrado.png");
    Player.id = PLAYER_ID;
    Player.collision.halfExtents = Vector2D (COLLISION_HALF_EXTENT, COLLISION_HALF_EXTENT);
    collisionManager.add (&Player);

    lamp.sprite ("lampada.png");
    lamp.id = LAMP_ID;
    lamp.body.position = Vector2D (LAMP_COL, LAMP_ROW);
    lamp.collision.halfExtents = Vector2D (COLLISION_HALF_EXTENT, COLLISION_HALF_EXTENT);
    collisionManager.add (&lamp);
    view.registerNPC (&lamp);

    battery.sprite ("pilha.png");
    battery.id = BATTERY_ID;
    battery.body.position = Vector2D (BATTERY_COL, BATTERY_ROW);
    battery.collision.halfExtents = Vector2D (COLLISION_HALF_EXTENT, COLLISION_HALF_EXTENT);
    collisionManager.add (&battery);
    view.registerNPC (&battery);

    battery2.sprite ("pilha.png");
    battery2.id = BATTERY2_ID;
    battery2.body.position = Vector2D (BATTERY2_COL, BATTERY2_ROW);
    battery2.collision.halfExtents = Vector2D (COLLISION_HALF_EXTENT, COLLISION_HALF_EXTENT);
    collisionManager.add (&battery2);
    view.registerNPC (&battery2);

    if (!spider.init (map, SPIDER_COL, SPIDER_ROW)) {
        std::cerr << "Erro: tile da aranha invalido" << std::endl;
        return 1;
    }
    spider.npc.id = SPIDER_ID;
    collisionManager.add (&spider.npc);
    view.registerNPC (&spider.npc);
    for (NPC& b : spider.bullets) {
        collisionManager.add (&b);
        view.registerNPC (&b);
    }

    wind.init (SPIDER_COL, SPIDER_ROW);
    view.m_highlightTiles = wind.tiles (map);

    view.registerNPC (&Player);

    if (!fireflies.init (map, {{3, 4}, {12, 4}, {LAMP_COL, LAMP_ROW}, {BATTERY_COL, BATTERY_ROW}}, FIREFLY_SEED)) {
        std::cerr << "Erro: nao ha tiles livres suficientes para os vagalumes" << std::endl;
        return 1;
    }
    for (Firefly& f : fireflies.items) {
        collisionManager.add (&f.npc);
        view.registerNPC (&f.npc);
    }

    view.setUpdateFunction  (UpdateInsideGameLoop);
    view.setBackgroundColor (200, 255, 200);
    view.setWallColor       (139, 69, 19);

    if (!view.init (1024, 768))
        return 1;
    view.setInitialCenter (3, 4);
    Player.body.position = Vector2D (3, 4);    

    view.run ();

    return 0;
}
