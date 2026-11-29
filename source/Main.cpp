

//
// Compilar (dentro de source/):
//   g++ -std=c++17 -Wno-misleading-indentation *.cpp -lsfml-system -lsfml-graphics -lsfml-window -o Jogo
//   ./Jogo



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

static const float COLLISION_HALF_EXTENT = 0.45f;
static const EntityId LAMP_ID = 101;
static const int LAMP_COL = 3;
static const int LAMP_ROW = 14;

NPC       Player;
TileMap   map;
GameVisualizer view (&map);
CollisionManager collisionManager;
Fireflies fireflies;
NPC       lamp;
Missions  missions;

static const unsigned FIREFLY_SEED = 2026;

//--------------------------------------------------------------

void UpdateInsideGameLoop (float deltaTime, sf::Event event) {
   (void) event;

   Player.body.position.x = view.m_centerX;
   Player.body.position.y = view.m_centerY;

   fireflies.update (deltaTime, Player.body.position);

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

       const int index = fireflies.indexOfId (other);
       if (index >= 0 && missions.canCapture (fireflies.items[index].color, fireflies.followerCount ()))
           fireflies.capture (static_cast<std::size_t> (index));
   }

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

    view.registerNPC (&Player);

    if (!fireflies.init (map, {{3, 4}, {12, 4}, {LAMP_COL, LAMP_ROW}}, FIREFLY_SEED)) {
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

    view.run ();

    return 0;
}
