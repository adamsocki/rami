#ifndef GAME_MANAGER_H
#define GAME_MANAGER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_SYSTEMS 32
#define MAX_EVENTS 256

// Forward declarations
struct GameManager;
struct Entity;

// System function types
typedef void (*SystemInitFunc)(struct GameManager* gm);
typedef void (*SystemUpdateFunc)(struct GameManager* gm, float dt);
typedef void (*SystemCleanupFunc)(struct GameManager* gm);

// System structure
struct System {
    char name[64];
    int priority;                    // Lower = runs first
    int enabled;
    int editor_only;                 // Only runs in editor mode
    int play_only;                   // Only runs in play mode
    
    SystemInitFunc init;
    SystemUpdateFunc update;
    SystemCleanupFunc cleanup;
};

// Event types
enum EventType {
    Event_None = 0,
    
    // Physics events
    Event_Collision,
    Event_TriggerEnter,
    Event_TriggerExit,
    Event_TriggerStay,
    
    // Gameplay events
    Event_Damage,
    Event_Heal,
    Event_Death,
    Event_Spawn,
    
    // Interaction events
    Event_Interact,
    Event_PickUp,
    Event_Drop,
    Event_Use,
    
    // State events
    Event_StateEnter,
    Event_StateExit,
    Event_AnimationEnd,
    
    // Level events
    Event_LevelStart,
    Event_LevelEnd,
    Event_Checkpoint,
    
    // Custom events (user-defined)
    Event_Custom,
    
    Event_Count
};

// Event structure
struct Event {
    enum EventType type;
    int entity_a;                    // Entity ID
    int entity_b;                    // Entity ID (for collision/trigger)
    int custom_type;                 // For Event_Custom
    float data[8];                   // Generic data payload
};

// Event queue
struct EventQueue {
    struct Event events[MAX_EVENTS];
    int head;
    int tail;
    int count;
};

// Game Manager - orchestrates all systems
struct GameManager {
    // Systems
    struct System systems[MAX_SYSTEMS];
    int system_count;
    int systems_sorted;              // Flag to track if sorted by priority
    
    // Game state
    int paused;                      // Pauses gameplay systems
    int editor_mode;                 // Editor vs play mode
    float time_scale;                // Time multiplier
    
    // Timing
    float delta_time;
    float fixed_delta_time;
    float accumulated_time;
    double total_time;
    
    // Event queue
    struct EventQueue event_queue;
    
    // Level state
    char current_level[256];
    int level_loaded;
    int pending_level_change;
    char pending_level[256];
};

// Game Manager functions
void InitGameManager(struct GameManager* gm);
void CleanupGameManager(struct GameManager* gm);

// System management
void RegisterSystem(struct GameManager* gm, const char* name, int priority,
                   SystemInitFunc init, SystemUpdateFunc update, SystemCleanupFunc cleanup);
void SetSystemEnabled(struct GameManager* gm, const char* name, int enabled);
void SetSystemEditorOnly(struct GameManager* gm, const char* name, int editor_only);
void SetSystemPlayOnly(struct GameManager* gm, const char* name, int play_only);
struct System* GetSystem(struct GameManager* gm, const char* name);

// Execution
void InitAllSystems(struct GameManager* gm);
void UpdateAllSystems(struct GameManager* gm, float dt);
void CleanupAllSystems(struct GameManager* gm);

// Game state
void SetGamePaused(struct GameManager* gm, int paused);
void SetEditorMode(struct GameManager* gm, int editor_mode);
void ToggleEditorMode(struct GameManager* gm);

// Event queue
void QueueEvent(struct GameManager* gm, struct Event* event);
int DequeueEvent(struct GameManager* gm, struct Event* out_event);
void ClearEventQueue(struct GameManager* gm);
int GetEventCount(struct GameManager* gm);

// Level management
void RequestLevelChange(struct GameManager* gm, const char* level_path);
void ProcessPendingLevelChange(struct GameManager* gm);

#ifdef __cplusplus
}
#endif

#endif // GAME_MANAGER_H
