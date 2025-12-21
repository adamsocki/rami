#ifndef ENDLESS_RUNNER_TYPES_H
#define ENDLESS_RUNNER_TYPES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// CONSTANTS
// ============================================================================

#define ER_LANE_COUNT 3
#define ER_LANE_WIDTH 2.5f
#define ER_TRACK_WIDTH (ER_LANE_COUNT * ER_LANE_WIDTH)

#define ER_MAX_TRACK_SEGMENTS 64
#define ER_MAX_OBSTACLES 256
#define ER_SEGMENT_LENGTH 10.0f
#define ER_VISIBLE_DISTANCE 150.0f

#define ER_PLAYER_HEIGHT 1.0f
#define ER_GRAVITY 25.0f
#define ER_JUMP_FORCE 12.0f
#define ER_DOUBLE_JUMP_FORCE 10.0f
#define ER_LANE_CHANGE_SPEED 15.0f

#define ER_BASE_SPEED 15.0f
#define ER_MAX_SPEED 50.0f
#define ER_SPEED_INCREASE 0.08f
#define ER_SPEED_INTERVAL 10.0f

#define ER_OBSTACLE_SPAWN_CHANCE 0.4f
#define ER_RESTART_COOLDOWN 1.5f

// ============================================================================
// ENUMS
// ============================================================================

enum ObstacleType {
    OBSTACLE_LOW_BLOCK = 0,
    OBSTACLE_HIGH_BLOCK,
    OBSTACLE_FULL_BLOCK,
    OBSTACLE_COUNT
};

enum GamePhase {
    PHASE_PLAYING = 0,
    PHASE_GAME_OVER,
    PHASE_RESTARTING
};

// ============================================================================
// DATA STRUCTURES
// ============================================================================

struct PlayerData {
    float position[3];
    float velocity[3];
    int currentLane;
    int targetLane;
    int grounded;
    int canDoubleJump;
    float laneLerp;
};

struct TrackSegment {
    float positionZ;
    int active;
    int hasObstacle[ER_LANE_COUNT];
    int obstacleType[ER_LANE_COUNT];
};

struct ObstacleData {
    float position[3];
    int type;
    int lane;
    int active;
};

struct GameState {
    enum GamePhase phase;
    float speed;
    float speedMultiplier;
    float distance;
    float timeElapsed;
    float timeSinceSpeedUp;
    int score;
    int highScore;
    float restartTimer;
};

struct VisualState {
    float fovCurrent;
    float fovTarget;
    float emissivePulse;
    float speedLinesIntensity;
    int32_t floorMaterialId;
    int32_t obstacleMaterialIds[OBSTACLE_COUNT];
    int32_t playerMaterialId;
    int32_t edgeMaterialId;
    int32_t floorMeshId;
    int32_t obstacleMeshIds[OBSTACLE_COUNT];
    int32_t playerMeshId;
    int32_t edgeMeshId;
};

// ============================================================================
// MAIN STATE STRUCTURE
// ============================================================================

struct EndlessRunnerState {
    struct PlayerData player;
    struct GameState game;
    struct VisualState visuals;

    struct TrackSegment segments[ER_MAX_TRACK_SEGMENTS];
    int segmentCount;
    float nextSegmentZ;

    struct ObstacleData obstacles[ER_MAX_OBSTACLES];
    int obstacleCount;

    int32_t cubeMeshIndex;

    int initialized;
};

#ifdef __cplusplus
}
#endif

#endif // ENDLESS_RUNNER_TYPES_H
