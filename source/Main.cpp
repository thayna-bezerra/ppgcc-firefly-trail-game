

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

static const float COLLISION_HALF_EXTENT = 0.45f;

NPC       Player;
TileMap   map;
GameVisualizer view (&map);
CollisionManager collisionManager;
Fireflies fireflies;

static const unsigned FIREFLY_SEED = 2026;

//--------------------------------------------------------------

void UpdateInsideGameLoop (float deltaTime, sf::Event event) {
   (void) event;

   Player.body.position.x = view.m_centerX;
   Player.body.position.y = view.m_centerY;

   fireflies.update (deltaTime);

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
    view.registerNPC (&Player);

    if (!fireflies.init (map, {{3, 4}, {12, 4}}, FIREFLY_SEED)) {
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
