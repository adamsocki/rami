#include "game_manager.h"
#include "../log.h"
#include <string.h>
#include <stdlib.h>

// Comparison function for sorting systems by priority
static int CompareSystemPriority(const void* a, const void* b) {
    const struct System* sys_a = (const struct System*)a;
    const struct System* sys_b = (const struct System*)b;
    return sys_a->priority - sys_b->priority;
}

// Sort systems by priority (lower priority runs first)
static void SortSystems(struct GameManager* gm) {
    if (gm->systems_sorted || gm->system_count <= 1) return;
    
    qsort(gm->systems, gm->system_count, sizeof(struct System), CompareSystemPriority);
    gm->systems_sorted = 1;
    
    LOG_SYSTEM("Systems sorted by priority:\n");
    for (int i = 0; i < gm->system_count; i++) {
        LOG_SYSTEM("  [%d] %s (priority %d)\n", i, gm->systems[i].name, gm->systems[i].priority);
    }
}

void InitGameManager(struct GameManager* gm) {
    if (!gm) return;
    
    memset(gm, 0, sizeof(struct GameManager));
    
    gm->system_count = 0;
    gm->systems_sorted = 0;
    gm->paused = 0;
    gm->editor_mode = 0;
    gm->time_scale = 1.0f;
    
    gm->delta_time = 0.0f;
    gm->fixed_delta_time = 1.0f / 60.0f;  // 60 FPS fixed timestep
    gm->accumulated_time = 0.0f;
    gm->total_time = 0.0;
    
    // Initialize event queue
    gm->event_queue.head = 0;
    gm->event_queue.tail = 0;
    gm->event_queue.count = 0;
    
    gm->current_level[0] = '\0';
    gm->level_loaded = 0;
    gm->pending_level_change = 0;
    gm->pending_level[0] = '\0';
    
    LOG_SYSTEM("Game Manager initialized\n");
}

void CleanupGameManager(struct GameManager* gm) {
    if (!gm) return;
    
    CleanupAllSystems(gm);
    ClearEventQueue(gm);
    
    LOG_SYSTEM("Game Manager cleaned up\n");
}

void RegisterSystem(struct GameManager* gm, const char* name, int priority,
                   SystemInitFunc init, SystemUpdateFunc update, SystemCleanupFunc cleanup) {
    if (!gm || !name) return;
    
    if (gm->system_count >= MAX_SYSTEMS) {
        LOG_ERROR("Cannot register system '%s': max systems reached (%d)\n", name, MAX_SYSTEMS);
        return;
    }
    
    struct System* sys = &gm->systems[gm->system_count];
    memset(sys, 0, sizeof(struct System));
    
    strncpy(sys->name, name, sizeof(sys->name) - 1);
    sys->name[sizeof(sys->name) - 1] = '\0';
    sys->priority = priority;
    sys->enabled = 1;
    sys->editor_only = 0;
    sys->play_only = 0;
    sys->init = init;
    sys->update = update;
    sys->cleanup = cleanup;
    
    gm->system_count++;
    gm->systems_sorted = 0;  // Need to re-sort
    
    LOG_SYSTEM("Registered system: %s (priority %d)\n", name, priority);
}

void SetSystemEnabled(struct GameManager* gm, const char* name, int enabled) {
    struct System* sys = GetSystem(gm, name);
    if (sys) {
        sys->enabled = enabled;
        LOG_SYSTEM("System '%s' %s\n", name, enabled ? "enabled" : "disabled");
    }
}

void SetSystemEditorOnly(struct GameManager* gm, const char* name, int editor_only) {
    struct System* sys = GetSystem(gm, name);
    if (sys) {
        sys->editor_only = editor_only;
    }
}

void SetSystemPlayOnly(struct GameManager* gm, const char* name, int play_only) {
    struct System* sys = GetSystem(gm, name);
    if (sys) {
        sys->play_only = play_only;
    }
}

struct System* GetSystem(struct GameManager* gm, const char* name) {
    if (!gm || !name) return NULL;
    
    for (int i = 0; i < gm->system_count; i++) {
        if (strcmp(gm->systems[i].name, name) == 0) {
            return &gm->systems[i];
        }
    }
    return NULL;
}

void InitAllSystems(struct GameManager* gm) {
    if (!gm) return;
    
    SortSystems(gm);
    
    LOG_SYSTEM("Initializing %d systems...\n", gm->system_count);
    
    for (int i = 0; i < gm->system_count; i++) {
        struct System* sys = &gm->systems[i];
        if (sys->init) {
            LOG_SYSTEM("  Init: %s\n", sys->name);
            sys->init(gm);
        }
    }
}

void UpdateAllSystems(struct GameManager* gm, float dt) {
    if (!gm) return;
    
    SortSystems(gm);
    
    // Apply time scale
    float scaled_dt = dt * gm->time_scale;
    gm->delta_time = scaled_dt;
    gm->total_time += scaled_dt;
    
    // Update each system in priority order
    for (int i = 0; i < gm->system_count; i++) {
        struct System* sys = &gm->systems[i];
        
        // Skip disabled systems
        if (!sys->enabled) continue;
        
        // Skip editor-only systems when not in editor mode
        if (sys->editor_only && !gm->editor_mode) continue;
        
        // Skip play-only systems when in editor mode or paused
        if (sys->play_only && (gm->editor_mode || gm->paused)) continue;
        
        if (sys->update) {
            sys->update(gm, scaled_dt);
        }
    }
}

void CleanupAllSystems(struct GameManager* gm) {
    if (!gm) return;
    
    LOG_SYSTEM("Cleaning up %d systems...\n", gm->system_count);
    
    // Cleanup in reverse order
    for (int i = gm->system_count - 1; i >= 0; i--) {
        struct System* sys = &gm->systems[i];
        if (sys->cleanup) {
            LOG_SYSTEM("  Cleanup: %s\n", sys->name);
            sys->cleanup(gm);
        }
    }
}

void SetGamePaused(struct GameManager* gm, int paused) {
    if (!gm) return;
    gm->paused = paused;
    LOG_SYSTEM("Game %s\n", paused ? "paused" : "resumed");
}

void SetEditorMode(struct GameManager* gm, int editor_mode) {
    if (!gm) return;
    gm->editor_mode = editor_mode;
    LOG_SYSTEM("Editor mode: %s\n", editor_mode ? "ON" : "OFF");
}

void ToggleEditorMode(struct GameManager* gm) {
    if (!gm) return;
    SetEditorMode(gm, !gm->editor_mode);
}

void QueueEvent(struct GameManager* gm, struct Event* event) {
    if (!gm || !event) return;
    
    if (gm->event_queue.count >= MAX_EVENTS) {
        LOG_ERROR("Event queue full, dropping event type %d\n", event->type);
        return;
    }
    
    gm->event_queue.events[gm->event_queue.tail] = *event;
    gm->event_queue.tail = (gm->event_queue.tail + 1) % MAX_EVENTS;
    gm->event_queue.count++;
}

int DequeueEvent(struct GameManager* gm, struct Event* out_event) {
    if (!gm || !out_event) return 0;
    
    if (gm->event_queue.count == 0) return 0;
    
    *out_event = gm->event_queue.events[gm->event_queue.head];
    gm->event_queue.head = (gm->event_queue.head + 1) % MAX_EVENTS;
    gm->event_queue.count--;
    
    return 1;
}

void ClearEventQueue(struct GameManager* gm) {
    if (!gm) return;
    
    gm->event_queue.head = 0;
    gm->event_queue.tail = 0;
    gm->event_queue.count = 0;
}

int GetEventCount(struct GameManager* gm) {
    if (!gm) return 0;
    return gm->event_queue.count;
}

void RequestLevelChange(struct GameManager* gm, const char* level_path) {
    if (!gm || !level_path) return;
    
    strncpy(gm->pending_level, level_path, sizeof(gm->pending_level) - 1);
    gm->pending_level[sizeof(gm->pending_level) - 1] = '\0';
    gm->pending_level_change = 1;
    
    LOG_SYSTEM("Level change requested: %s\n", level_path);
}

void ProcessPendingLevelChange(struct GameManager* gm) {
    if (!gm || !gm->pending_level_change) return;
    
    // This will be implemented when level loading is added
    LOG_SYSTEM("Processing level change to: %s\n", gm->pending_level);
    
    strncpy(gm->current_level, gm->pending_level, sizeof(gm->current_level) - 1);
    gm->current_level[sizeof(gm->current_level) - 1] = '\0';
    gm->pending_level_change = 0;
    gm->level_loaded = 1;
}
