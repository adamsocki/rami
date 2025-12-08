#include "entity.h"
#include "log.h"

static void InitializeEntityTypeBuffer(struct EntityTypeBuffer* buffer, int32 capacity, int32 sizeInBytes) {
    buffer->count = 0;
    buffer->capacity = capacity;
    buffer->sizeInBytes = sizeInBytes;
    buffer->entities = malloc(capacity * sizeInBytes);
    if (!buffer->entities) {
        fprintf(stderr, "Failed to allocate entity buffer\n");
        return;
    }
    memset(buffer->entities, 0, capacity * sizeInBytes);
}

void InitializeEntityManager(struct EntityManager* em) {
    em->entityCapacity = 100000;
    em->entities = (struct EntityInfo*)malloc(sizeof(struct EntityInfo) * em->entityCapacity);
    if (!em->entities) {
        fprintf(stderr, "Failed to allocate entity info array\n");
        return;
    }
    
    memset(em->entities, 0, sizeof(struct EntityInfo) * em->entityCapacity);
    em->nextID = 0;
    em->freeListCount = 0;
    
    // Initialize entity type buffers
    InitializeEntityTypeBuffer(&em->buffers[EntityType_GameObject], 10000, sizeof(struct GameObject));
    InitializeEntityTypeBuffer(&em->buffers[EntityType_Player], 100, sizeof(struct Player));
    InitializeEntityTypeBuffer(&em->buffers[EntityType_Enemy], 1000, sizeof(struct Enemy));
    InitializeEntityTypeBuffer(&em->buffers[EntityType_Projectile], 5000, sizeof(struct Projectile));
    
    LOG_SYSTEM("Entity manager initialized\n");
}

void CleanupEntityManager(struct EntityManager* em) {
    if (!em) return;
    
    // Free entity buffers
    for (int32 i = 0; i < EntityType_Count; i++) {
        if (em->buffers[i].entities) {
            free(em->buffers[i].entities);
            em->buffers[i].entities = NULL;
        }
    }
    
    // Free entity info array
    if (em->entities) {
        free(em->entities);
        em->entities = NULL;
    }
    
    LOG_SYSTEM("Entity manager cleaned up\n");
}

struct EntityHandle AddEntity(struct EntityManager* em, enum EntityType type) {
    if (!em || type < 0 || type >= EntityType_Count) {
        fprintf(stderr, "Invalid entity manager or type\n");
        struct EntityHandle invalidHandle = {0, -1, EntityType_GameObject};
        return invalidHandle;
    }
    
    int32 nextFreeIdInIndex = em->nextID;
    
    if (em->freeListCount > 0) {
        nextFreeIdInIndex = em->freeList[em->freeListCount - 1];
        em->freeListCount--;
    } else {
        if (em->nextID >= em->entityCapacity) {
            fprintf(stderr, "Entity capacity exceeded\n");
            struct EntityHandle invalidHandle = {0, -1, EntityType_GameObject};
            return invalidHandle;
        }
        em->nextID++;
    }
    
    struct EntityInfo* info = &em->entities[nextFreeIdInIndex];
    info->type = type;
    info->generation++;
    
    struct EntityTypeBuffer* buffer = &em->buffers[type];
    if (buffer->count >= buffer->capacity) {
        fprintf(stderr, "Entity type buffer capacity exceeded\n");
        struct EntityHandle invalidHandle = {0, -1, EntityType_GameObject};
        return invalidHandle;
    }
    
    info->indexInBuffer = buffer->count;
    buffer->count++;
    
    struct EntityHandle handle = {};
    handle.generation = info->generation;
    handle.indexInInfo = nextFreeIdInIndex;
    handle.type = type;
    
    return handle;
}

void DeleteEntity(struct EntityManager* em, struct EntityHandle handle) {
    if (!em || handle.indexInInfo < 0 || handle.indexInInfo >= em->entityCapacity) {
        return;
    }
    
    struct EntityInfo* info = &em->entities[handle.indexInInfo];
    
    if (info->generation != handle.generation || info->type != handle.type) {
        return;
    }
    
    // Add to free list
    em->freeList[em->freeListCount] = handle.indexInInfo;
    em->freeListCount++;
    
    // Move last entity in buffer to this position
    struct EntityTypeBuffer* buffer = &em->buffers[handle.type];
    if (buffer->count > 0) {
        buffer->count--;
        
        // If we're not removing the last entity, swap with the last one
        if (info->indexInBuffer < buffer->count) {
            void* lastEntity = ((unsigned char*)buffer->entities + (buffer->sizeInBytes * buffer->count));
            void* currentEntity = ((unsigned char*)buffer->entities + (buffer->sizeInBytes * info->indexInBuffer));
            
            // Copy last entity to current position
            memcpy(currentEntity, lastEntity, buffer->sizeInBytes);
            
            // Update the entity info for the moved entity
            for (int32 i = 0; i < em->entityCapacity; i++) {
                if (em->entities[i].type == handle.type && 
                    em->entities[i].indexInBuffer == buffer->count && 
                    em->entities[i].generation > 0) {
                    em->entities[i].indexInBuffer = info->indexInBuffer;
                    break;
                }
            }
        }
    }
    
    // Clear the entity info
    info->generation = 0;
    info->indexInBuffer = -1;
    info->type = EntityType_GameObject;
}

void* GetEntity(struct EntityManager* em, struct EntityHandle handle) {
    if (!em || handle.indexInInfo < 0 || handle.indexInInfo >= em->entityCapacity) {
        return NULL;
    }
    
    struct EntityInfo* info = &em->entities[handle.indexInInfo];
    
    if (info->generation != handle.generation) {
        return NULL;
    }
    if (info->type != handle.type) {
        return NULL;
    }
    
    struct EntityTypeBuffer* buffer = &em->buffers[info->type];
    
    return ((unsigned char*)buffer->entities + (buffer->sizeInBytes * info->indexInBuffer));
}

struct PositionComponent* GetPositionComponent(struct EntityManager* em, struct EntityHandle handle) {
    void* entity = GetEntity(em, handle);
    if (!entity) return NULL;
    
    switch (handle.type) {
        case EntityType_GameObject:
            return &((struct GameObject*)entity)->position;
        case EntityType_Player:
            return &((struct Player*)entity)->position;
        case EntityType_Enemy:
            return &((struct Enemy*)entity)->position;
        case EntityType_Projectile:
            return &((struct Projectile*)entity)->position;
        default:
            return NULL;
    }
}

struct VelocityComponent* GetVelocityComponent(struct EntityManager* em, struct EntityHandle handle) {
    void* entity = GetEntity(em, handle);
    if (!entity) return NULL;
    
    switch (handle.type) {
        case EntityType_GameObject:
            return &((struct GameObject*)entity)->velocity;
        case EntityType_Player:
            return &((struct Player*)entity)->velocity;
        case EntityType_Enemy:
            return &((struct Enemy*)entity)->velocity;
        case EntityType_Projectile:
            return &((struct Projectile*)entity)->velocity;
        default:
            return NULL;
    }
}

struct RenderComponent* GetRenderComponent(struct EntityManager* em, struct EntityHandle handle) {
    void* entity = GetEntity(em, handle);
    if (!entity) return NULL;
    
    switch (handle.type) {
        case EntityType_GameObject:
            return &((struct GameObject*)entity)->render;
        case EntityType_Player:
            return &((struct Player*)entity)->render;
        case EntityType_Enemy:
            return &((struct Enemy*)entity)->render;
        case EntityType_Projectile:
            return &((struct Projectile*)entity)->render;
        default:
            return NULL;
    }
}

struct GameObject* GetGameObject(struct EntityManager* em, struct EntityHandle handle) {
    if (handle.type != EntityType_GameObject) return NULL;
    return (struct GameObject*)GetEntity(em, handle);
}

struct Player* GetPlayer(struct EntityManager* em, struct EntityHandle handle) {
    if (handle.type != EntityType_Player) return NULL;
    return (struct Player*)GetEntity(em, handle);
}

struct Enemy* GetEnemy(struct EntityManager* em, struct EntityHandle handle) {
    if (handle.type != EntityType_Enemy) return NULL;
    return (struct Enemy*)GetEntity(em, handle);
}

struct Projectile* GetProjectile(struct EntityManager* em, struct EntityHandle handle) {
    if (handle.type != EntityType_Projectile) return NULL;
    return (struct Projectile*)GetEntity(em, handle);
}

void IterateAllEntities(struct EntityManager* em, EntityIteratorFunc callback, void* user_data) {
    if (!em || !callback) return;

    for (int32 i = 0; i < em->entityCapacity; i++) {
        struct EntityInfo* info = &em->entities[i];
        if (info->generation == 0) continue;

        struct EntityHandle handle = {info->generation, i, info->type};
        callback(em, handle, user_data);
    }
}

int32 GetActiveEntityCount(struct EntityManager* em) {
    if (!em) return 0;
    
    int32 count = 0;
    for (int32 i = 0; i < em->entityCapacity; i++) {
        if (em->entities[i].generation != 0) count++;
    }
    return count;
}