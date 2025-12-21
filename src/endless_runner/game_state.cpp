#include <string.h>

#include "game_state.h"
#include "endless_runner.h"
#include "er_utils.h"

void GameStateInit(struct GameState* game) {
    if (!game) return;

    memset(game, 0, sizeof(struct GameState));
    game->phase = PHASE_PLAYING;
    game->speed = ER_BASE_SPEED;
    game->speedMultiplier = 1.0f;
}

void GameStateUpdate(struct GameState* game, float dt) {
    if (!game) return;
    if (dt <= 0.0f) return;

    if (game->phase == PHASE_GAME_OVER || game->phase == PHASE_RESTARTING) {
        if (game->restartTimer > 0.0f) {
            game->restartTimer -= dt;
            if (game->restartTimer < 0.0f) {
                game->restartTimer = 0.0f;
            }
        }
        return;
    }

    if (game->phase != PHASE_PLAYING) return;

    game->timeElapsed += dt;
    game->distance += game->speed * dt;
    game->score = (int)game->distance;

    game->timeSinceSpeedUp += dt;
    if (game->timeSinceSpeedUp >= ER_SPEED_INTERVAL) {
        game->timeSinceSpeedUp = 0.0f;
        game->speedMultiplier += ER_SPEED_INCREASE;
        game->speed = ErClamp(ER_BASE_SPEED * game->speedMultiplier,
                              ER_BASE_SPEED, ER_MAX_SPEED);
    }
}

void GameStateGameOver(struct EndlessRunnerState* state) {
    if (!state) return;
    if (state->game.phase == PHASE_GAME_OVER) return;

    state->game.phase = PHASE_GAME_OVER;
    state->game.restartTimer = ER_RESTART_COOLDOWN;

    if (state->game.score > state->game.highScore) {
        state->game.highScore = state->game.score;
    }
}

void GameStateRestart(struct EndlessRunnerState* state) {
    if (!state) return;

    int highScore = state->game.highScore;
    GameStateInit(&state->game);
    state->game.highScore = highScore;

    PlayerReset(&state->player);
    TrackReset(state);
    ObstacleReset(state);
}
