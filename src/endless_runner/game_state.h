#ifndef ER_GAME_STATE_H
#define ER_GAME_STATE_H

#include "endless_runner_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void GameStateInit(struct GameState* game);
void GameStateUpdate(struct GameState* game, float dt);
void GameStateRestart(struct EndlessRunnerState* state);
void GameStateGameOver(struct EndlessRunnerState* state);

#ifdef __cplusplus
}
#endif

#endif // ER_GAME_STATE_H
