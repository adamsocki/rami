#ifndef ENTITY_H
#define ENTITY_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int32_t int32;

struct EntityTypeBuffer 
{
    int32 count;
    int32 capacity;
    int32 sizeInBytes;
    void* entities;
};

enum EntityType
{
    EntityType_GameObject,
    EntityType_Player,
    EntityType_Enemy,
    EntityType_Projectile,
    
    EntityType_Count
};

struct EntityInfo {
    int32 generation;
    int32 indexInBuffer;

    enum EntityType type;
};

struct EntityHandle
{
    int32 generation;
    int32 indexInInfo;
    enum EntityType type;
};

struct EntityManager
{
    struct EntityTypeBuffer buffers[EntityType_Count];
    int32 entityCapacity;
    
    struct EntityInfo* entities;
    
    int32 freeList[1000];
    int32 freeListCount;
    
    int32 nextID;
};

// Basic entity components
struct PositionComponent
{
    float x, y, z;
};

struct VelocityComponent
{
    float vx, vy, vz;
};

struct RenderComponent
{
    float r, g, b, a;
    float size;
    int32 mesh_index;      // index into loaded meshes, -1 for default cube
    int32 material_index;  // index into materials, -1 for vertex color
};

struct GameObject
{
    struct PositionComponent position;
    struct VelocityComponent velocity;
    struct RenderComponent render;
};

struct Player
{
    struct PositionComponent position;
    struct VelocityComponent velocity;
    struct RenderComponent render;
    float health;
};

struct Enemy
{
    struct PositionComponent position;
    struct VelocityComponent velocity;
    struct RenderComponent render;
    float health;
    float speed;
};

struct Projectile
{
    struct PositionComponent position;
    struct VelocityComponent velocity;
    struct RenderComponent render;
    float damage;
    float lifetime;
};

// Entity manager functions
void InitializeEntityManager(struct EntityManager* em);
void CleanupEntityManager(struct EntityManager* em);

struct EntityHandle AddEntity(struct EntityManager* em, enum EntityType type);
void DeleteEntity(struct EntityManager* em, struct EntityHandle handle);

void* GetEntity(struct EntityManager* em, struct EntityHandle handle);

// Component access functions
struct PositionComponent* GetPositionComponent(struct EntityManager* em, struct EntityHandle handle);
struct VelocityComponent* GetVelocityComponent(struct EntityManager* em, struct EntityHandle handle);
struct RenderComponent* GetRenderComponent(struct EntityManager* em, struct EntityHandle handle);

// Entity type specific access
struct GameObject* GetGameObject(struct EntityManager* em, struct EntityHandle handle);
struct Player* GetPlayer(struct EntityManager* em, struct EntityHandle handle);
struct Enemy* GetEnemy(struct EntityManager* em, struct EntityHandle handle);
struct Projectile* GetProjectile(struct EntityManager* em, struct EntityHandle handle);

// Entity iteration functions
typedef void (*EntityIteratorFunc)(struct EntityManager* em, struct EntityHandle handle, void* user_data);

void IterateAllEntities(struct EntityManager* em, EntityIteratorFunc callback, void* user_data);
int32 GetActiveEntityCount(struct EntityManager* em);

#ifdef __cplusplus
}
#endif

#endif