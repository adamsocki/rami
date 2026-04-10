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

#ifdef __cplusplus
} // end extern "C"

// Level data structure — C++ only (contains ComponentArrays with MArray<T>)
struct LevelData {
    char name[LEVEL_NAME_LEN];
    char id[LEVEL_NAME_LEN];
    int version;
    LevelMode mode;

    // Entity and component storage
    LEEntityTable    entity_table;
    ComponentArrays  components;

    // Level metadata
    char file_path[LEVEL_PATH_LEN];
    int modified;
};

// Level management
void InitLevelData(LevelData* level);
void ClearLevelData(LevelData* level);

// Level save/load
int SaveLevel(LevelData* level, const char* path);
int LoadLevel(LevelData* level, const char* path);

// Level helpers
void SetLevelName(LevelData* level, const char* name);
void SetLevelId(LevelData* level, const char* id);
void SetLevelMode(LevelData* level, LevelMode mode);
void MarkLevelModified(LevelData* level);
void ClearLevelModified(LevelData* level);

// Entity creation helpers for levels
LEEntityHandle CreateLevelEntity(LevelData* level, EntityRole role, const char* name);
void DestroyLevelEntity(LevelData* level, LEEntityHandle handle);

// Quick entity setup functions
LEEntityHandle CreatePropEntity(LevelData* level, const char* name, const char* model_path,
                                float x, float y, float z);
LEEntityHandle CreateCharacterEntity(LevelData* level, const char* name, const char* model_path,
                                     float x, float y, float z);
LEEntityHandle CreateCameraEntity(LevelData* level, const char* name, CameraMode mode,
                                  float x, float y, float z);
unsigned int GetCameraRigPresetModules(CameraRigPreset preset);
LEEntityHandle CreateCameraRigEntity(LevelData* level, const char* name, CameraRigPreset preset,
                                     float x, float y, float z);
LEEntityHandle CreateSpawnPointEntity(LevelData* level, const char* name, const char* spawn_tag,
                                      float x, float y, float z);
LEEntityHandle CreateTransitionEntity(LevelData* level, const char* name,
                                      const char* target_level, const char* target_spawn,
                                      float x, float y, float z);

#endif // __cplusplus

#endif // LEVEL_DATA_H
