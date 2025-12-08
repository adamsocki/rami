struct FreeList 
{
	int32 freeList[1000];
	int32 freelistCount;
};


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

	EntityType_Count
};

struct EntityInfo {
	int32 generation;
	int32 indexInBuffer;

	EntityType type;
};

struct EntityHandle
{
	int32 generation;
	int32 indexInInfo;
	EntityType type;
};

struct EntityManager
{
	EntityTypeBuffer buffers[EntityType_Count];
	int32 entityCapacity;

	EntityInfo* entities;

	int32 freeList[1000];
	int32 freeListCount;

	int32 nextID;
};


void* GetEntity(EntityManager* em, EntityHandle handle) {
	if (handle.indexInInfo >= em->entityCapacity) {
		return NULL;
	}

	EntityInfo* info = &em->entities[handle.indexInInfo];

	if (info->generation != handle.generation) {
		return NULL;
	}
	if (info->type != handle.type) {
		return NULL;
	}

	EntityTypeBuffer* buffer = &em->buffers[info->type];

	return ((u8*)buffer->entities + (buffer->sizeInBytes * info->indexInBuffer));
}


void DeleteEntity(EntityManager* em, EntityHandle handle) 
{
	em->freeList[em->freeListCount] = handle.indexInInfo;
	em->freeListCount++;

	EntityTypeBuffer* buffer = &em->buffers[handle.type];
	EntityInfo* info = &em->entities[handle.indexInInfo];
	EntityHandle handleOfSwappedEntity;

	buffer->count--;
}

EntityHandle AddEntity(EntityManager* em, EntityType type) 
{
	int32 nextFreeIdInIndex = em->nextID;

	if (em->freeListCount > 0) {
		nextFreeIdInIndex = em->freeList[em->freeListCount - 1];
		em->freeListCount--;
	}
	else {
		em->nextID++;
	}

	EntityInfo* info = &em->entities[nextFreeIdInIndex];
	info->type = type;
	info->generation++;

	EntityTypeBuffer* buffer = &em->buffers[type];
	info->indexInBuffer = buffer->count;
	buffer->count++;

	EntityHandle handle = {};
	handle.generation = info->generation;
	handle.indexInInfo = nextFreeIdInIndex;
	handle.type = type;

	return handle;
}


void InitializeEntityManager(EntityManager* em) {
	// Entity Manager
	em->entityCapacity = 100000;
	em->entities = (EntityInfo*)malloc(sizeof(EntityInfo) * em->entityCapacity);
	
	memset(em->entities, 0, sizeof(EntityInfo) * em->entityCapacity);
	em->nextID = 0;
}