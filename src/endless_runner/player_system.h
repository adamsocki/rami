#ifndef ER_PLAYER_SYSTEM_H
#define ER_PLAYER_SYSTEM_H

#include "endless_runner_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void PlayerInit(struct PlayerData* player);
void PlayerUpdate(struct PlayerData* player, float speed, float dt);
void PlayerMoveLeft(struct PlayerData* player);
void PlayerMoveRight(struct PlayerData* player);
void PlayerJump(struct PlayerData* player);
void PlayerReset(struct PlayerData* player);

#ifdef __cplusplus
}
#endif

#endif // ER_PLAYER_SYSTEM_H
