#ifndef LEVEL_DATA_H
#define LEVEL_DATA_H

#include "../core/component.h"
#include "../core/le_entity.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LEVEL_NAME_LEN 64
#define LEVEL_PATH_LEN 256
#define LEVEL_VERSION 1

// Level mode
enum LevelMode {
    LevelMode_2D,
    LevelMode_3D
};

enum CameraRigPreset {
    CameraRigPreset_Editor,
    CameraRigPreset_Gameplay,
    CameraRigPreset_Cinematic
};

// Level data structure
struct LevelData {
    char name[LEVEL_NAME_LEN];
    char id[LEVEL_NAME_LEN];
    int version;
    enum LevelMode mode;
    
    // Entity and component storage
    struct LEEntityTable entity_table;
    struct ComponentArrays components;
    
    // Level metadata
    char file_path[LEVEL_PATH_LEN];
    int modified;
};

// Level management
void InitLevelData(struct LevelData* level);
void ClearLevelData(struct LevelData* level);

// Level save/load
int SaveLevel(struct LevelData* level, const char* path);
int LoadLevel(struct LevelData* level, const char* path);

// Level helpers
void SetLevelName(struct LevelData* level, const char* name);
void SetLevelId(struct LevelData* level, const char* id);
void SetLevelMode(struct LevelData* level, enum LevelMode mode);
void MarkLevelModified(struct LevelData* level);
void ClearLevelModified(struct LevelData* level);

// Entity creation helpers for levels
struct LEEntityHandle CreateLevelEntity(struct LevelData* level, enum EntityRole role, const char* name);
void DestroyLevelEntity(struct LevelData* level, struct LEEntityHandle handle);

// Quick entity setup functions
struct LEEntityHandle CreatePropEntity(struct LevelData* level, const char* name, const char* model_path,
                                       float x, float y, float z);
struct LEEntityHandle CreateCharacterEntity(struct LevelData* level, const char* name, const char* model_path,
                                            float x, float y, float z);
struct LEEntityHandle CreateCameraEntity(struct LevelData* level, const char* name, enum CameraMode mode,
                                         float x, float y, float z);
unsigned int GetCameraRigPresetModules(enum CameraRigPreset preset);
struct LEEntityHandle CreateCameraRigEntity(struct LevelData* level, const char* name, enum CameraRigPreset preset,
                                            float x, float y, float z);
struct LEEntityHandle CreateSpawnPointEntity(struct LevelData* level, const char* name, const char* spawn_tag,
                                             float x, float y, float z);
struct LEEntityHandle CreateTransitionEntity(struct LevelData* level, const char* name, 
                                             const char* target_level, const char* target_spawn,
                                             float x, float y, float z);

#ifdef __cplusplus
}
#endif

#endif // LEVEL_DATA_H
