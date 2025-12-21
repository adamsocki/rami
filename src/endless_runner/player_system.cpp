#include <string.h>

#include "player_system.h"
#include "er_utils.h"

void PlayerInit(struct PlayerData* player) {
    if (!player) return;

    memset(player, 0, sizeof(struct PlayerData));
    player->currentLane = 1;
    player->targetLane = 1;
    player->grounded = 1;
    player->canDoubleJump = 1;
    player->position[1] = ER_PLAYER_HEIGHT / 2.0f;
    player->laneLerp = 1.0f;
}

void PlayerUpdate(struct PlayerData* player, float speed, float dt) {
    if (!player) return;
    (void)speed;

    if (player->currentLane != player->targetLane) {
        player->laneLerp += ER_LANE_CHANGE_SPEED * dt / ER_LANE_WIDTH;
        if (player->laneLerp >= 1.0f) {
            player->laneLerp = 1.0f;
            player->currentLane = player->targetLane;
        }
    }

    float startX = ErLaneX(player->currentLane);
    float targetX = ErLaneX(player->targetLane);
    if (player->currentLane != player->targetLane) {
        player->position[0] = ErLerp(startX, targetX, player->laneLerp);
    } else {
        player->position[0] = targetX;
    }

    if (!player->grounded) {
        player->velocity[1] -= ER_GRAVITY * dt;
        player->position[1] += player->velocity[1] * dt;

        float groundY = ER_PLAYER_HEIGHT / 2.0f;
        if (player->position[1] <= groundY) {
            player->position[1] = groundY;
            player->velocity[1] = 0.0f;
            player->grounded = 1;
            player->canDoubleJump = 1;
        }
    }

    player->position[2] = 0.0f;
}

void PlayerMoveLeft(struct PlayerData* player) {
    if (!player) return;

    if (player->targetLane > 0 && player->laneLerp >= 0.8f) {
        if (player->currentLane == player->targetLane) {
            player->targetLane--;
            player->laneLerp = 0.0f;
        }
    }
}

void PlayerMoveRight(struct PlayerData* player) {
    if (!player) return;

    if (player->targetLane < ER_LANE_COUNT - 1 && player->laneLerp >= 0.8f) {
        if (player->currentLane == player->targetLane) {
            player->targetLane++;
            player->laneLerp = 0.0f;
        }
    }
}

void PlayerJump(struct PlayerData* player) {
    if (!player) return;

    if (player->grounded) {
        player->velocity[1] = ER_JUMP_FORCE;
        player->grounded = 0;
    } else if (player->canDoubleJump) {
        player->velocity[1] = ER_DOUBLE_JUMP_FORCE;
        player->canDoubleJump = 0;
    }
}

void PlayerReset(struct PlayerData* player) {
    PlayerInit(player);
}
