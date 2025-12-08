#include "rami.h"

static int game_initialized = 0;

void GameInit() {
    if (game_initialized) return;
    game_initialized = 1;
    
    // Create some test entities
    for (int i = 0; i < 10; i++) {
        for (int j = 0; j < 10; j++) {
            struct EntityHandle handle = AddEntity(&rami->entityManager, EntityType_GameObject);
            struct GameObject* obj = GetGameObject(&rami->entityManager, handle);
            if (obj) {
                obj->position.x = (float)(i - 5) * 2.0f;
                obj->position.y = 0.0f;
                obj->position.z = (float)(j - 5) * 2.0f;
                obj->render.r = (float)i / 10.0f;
                obj->render.g = (float)j / 10.0f;
                obj->render.b = 0.5f;
                obj->render.a = 1.0f;
                obj->render.size = 0.5f;
                obj->render.mesh_index = -1;  // Use default cube
                obj->render.material_index = -1;  // No material
            }
        }
    }
    LOG_SYSTEM("Created 100 test cubes\n");
}

void GameUpdate() {
    // Game logic update
}

void GameRender() {
    // Called before rendering - can be used to update render state
    if (!game_initialized) {
        GameInit();
    }
}

void GameInput() {
    if (rami->mouseButtonLeft) {
        LOG_INPUT("Game handling mouse click at: %.0f, %.0f\n", rami->mouseX, rami->mouseY);
    }
}