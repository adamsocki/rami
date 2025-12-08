#include "rami.h"

static struct EntityHandle testPlayer;
static struct EntityHandle testEnemy;
static int entitiesInitialized = 0;

void GameInit() {
    if (!entitiesInitialized) {
        LOG_SYSTEM("Initializing game entities...\n");
        
        // Check if rami and entity_manager are valid
        if (!rami) {
            LOG_SYSTEM("ERROR: rami is NULL\n");
            return;
        }
        
        // Create test player
        testPlayer = AddEntity(&rami->entityManager, EntityType_Player);
        if (testPlayer.indexInInfo != -1) {
            struct Player* player = GetPlayer(&rami->entityManager, testPlayer);
            if (player) {
                player->position.x = 0.0f;
                player->position.y = 0.0f;
                player->position.z = 0.0f;
                player->velocity.vx = 0.0f;
                player->velocity.vy = 0.0f;
                player->velocity.vz = 0.0f;
                player->render.r = 1.0f;
                player->render.g = 0.0f;
                player->render.b = 0.0f;
                player->render.a = 1.0f;
                player->render.size = 1.0f;
                player->health = 100.0f;
                LOG_SYSTEM("Test player created successfully\n");
            }
        }
        
        // Create test enemy
        testEnemy = AddEntity(&rami->entityManager, EntityType_Enemy);
        if (testEnemy.indexInInfo != -1) {
            struct Enemy* enemy = GetEnemy(&rami->entityManager, testEnemy);
            if (enemy) {
                enemy->position.x = 2.0f;
                enemy->position.y = 0.0f;
                enemy->position.z = 0.0f;
                enemy->velocity.vx = -0.5f;
                enemy->velocity.vy = 0.0f;
                enemy->velocity.vz = 0.0f;
                enemy->render.r = 0.0f;
                enemy->render.g = 0.0f;
                enemy->render.b = 1.0f;
                enemy->render.a = 1.0f;
                enemy->render.size = 1.0f;
                enemy->health = 50.0f;
                enemy->speed = 1.0f;
                LOG_SYSTEM("Test enemy created successfully\n");
            }
        }
        
        entitiesInitialized = 1;
    }
}

void GameRender() {
    rami->backgroundColor[0] = 0.1f;
    rami->backgroundColor[1] = 0.5f;
    rami->backgroundColor[2] = 0.2f;
    
    // Initialize entities on first render
    GameInit();
}

void GameInput() {
    if (!rami) return;

    // WASD camera movement
    int forward = glfwGetKey(rami->window, GLFW_KEY_W) == GLFW_PRESS;
    int backward = glfwGetKey(rami->window, GLFW_KEY_S) == GLFW_PRESS;
    int left = glfwGetKey(rami->window, GLFW_KEY_A) == GLFW_PRESS;
    int right = glfwGetKey(rami->window, GLFW_KEY_D) == GLFW_PRESS;
    int up = glfwGetKey(rami->window, GLFW_KEY_SPACE) == GLFW_PRESS;
    int down = glfwGetKey(rami->window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;

    ProcessCameraMovement(&rami->camera, forward, backward, left, right, up, down, rami->deltaTime);

    if (rami->mouseButtonLeft) {
        LOG_INPUT("Game handling mouse click at: %.0f, %.0f\n", rami->mouseX, rami->mouseY);
    }
}

void GameUpdate() {
    if (!entitiesInitialized) return;
    
    // Update test enemy position
    struct Enemy* enemy = GetEnemy(&rami->entityManager, testEnemy);
    if (enemy) {
        enemy->position.x += enemy->velocity.vx * rami->deltaTime;
        
        // Bounce back when reaching limits
        if (enemy->position.x < -3.0f || enemy->position.x > 3.0f) {
            enemy->velocity.vx = -enemy->velocity.vx;
        }
    }
}