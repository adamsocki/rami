#ifndef MY_MEMORY_H
#define MY_MEMORY_H

#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "types.h"

#ifndef ASSERT
#define ASSERT(...) assert(__VA_ARGS__)
#endif

#define Bytes(n)     (n)
#define Kilobytes(n) (1024 * Bytes(n))
#define Megabytes(n) (1024 * Kilobytes(n))
#define Gigabytes(n) (1024 * Megabytes(n))

// -----------------------------------------------------------------------------
// Allocator interface
// -----------------------------------------------------------------------------

struct MAllocator;

typedef void *AllocateFunc(MAllocator *allocator, uint64 size);
typedef void  DeallocateFunc(MAllocator *allocator, void *data);

struct MAllocator {
    AllocateFunc   *allocate;
    DeallocateFunc *deallocate;
};

inline void *AllocateMem(MAllocator *allocator, uint64 size) {
    return allocator->allocate(allocator, size);
}

inline void DeallocateMem(MAllocator *allocator, void *data) {
    if (allocator->deallocate == NULL) { return; }
    allocator->deallocate(allocator, data);
}

// -----------------------------------------------------------------------------
// Memory arena (linear bump allocator — no per-allocation free)
// -----------------------------------------------------------------------------

struct MemoryArena : MAllocator {
    uint32  capacity;
    uint32  size;   // bytes used
    void   *ptr;
};

void *PushSizeMemoryArena(MemoryArena *arena, uint64 size);

inline void AllocateMemoryArena(MemoryArena *arena, uint64 capacity) {
    void *(*allocate)(MemoryArena *, uint64) = &PushSizeMemoryArena;
    arena->allocate   = (AllocateFunc *)allocate;
    arena->deallocate = NULL;

    arena->capacity = capacity;
    arena->size     = 0;
    arena->ptr      = malloc(capacity);
    memset(arena->ptr, 0, capacity);
}

inline void *PushSizeMemoryArena(MemoryArena *arena, uint64 size) {
    void *result = (uint8 *)arena->ptr + arena->size;
    arena->size += size;
    ASSERT(arena->size < arena->capacity);
    return result;
}

inline void ClearMemoryArena(MemoryArena *arena) {
    arena->size = 0;
}

#define PushSize(arena, count)            PushSizeMemoryArena(arena, count)
#define PushArray(arena, type, count)     (type *)PushSizeMemoryArena(arena, sizeof(type) * (count))

// -----------------------------------------------------------------------------
// MArray — fixed-capacity contiguous array, heap-allocated by default.
// Use MArrayEnsureCapacity for growth (realloc). Prefer this over DynamicArray
// for hot-path data that must be cache-friendly (e.g. component arrays).
// -----------------------------------------------------------------------------

template <typename T>
struct MArray {
    uint32  count;
    uint32  capacity;
    T      *data;

    inline T& operator[](const int index) const {
        return data[index];
    }
};

template <typename T>
MArray<T> MakeMArray(uint32 capacity) {
    MArray<T> array = {};
    array.count    = 0;
    array.capacity = capacity;
    if (capacity > 0) {
        array.data = (T *)malloc(sizeof(T) * capacity);
    }
    return array;
}

template <typename T>
MArray<T> MakeMArray(MAllocator *allocator, uint32 capacity) {
    MArray<T> array = {};
    array.count    = 0;
    array.capacity = capacity;
    if (capacity > 0) {
        array.data = (T *)AllocateMem(allocator, sizeof(T) * capacity);
    }
    return array;
}

// Grows the array using realloc if needed. Only valid for heap-allocated arrays
// (MakeMArray without an allocator). Do not call on arena-backed arrays.
template <typename T>
void MArrayEnsureCapacity(MArray<T> *array, uint32 capacity) {
    if (capacity <= array->capacity) { return; }
    uint32 newCapacity = array->capacity ? array->capacity * 2 : 8;
    while (newCapacity < capacity) { newCapacity *= 2; }
    array->data     = (T *)realloc(array->data, sizeof(T) * newCapacity);
    array->capacity = newCapacity;
}

template <typename T>
void PushBack(MArray<T> *array, T element) {
    ASSERT(array->count < array->capacity);
    array->data[array->count] = element;
    array->count++;
}

// Growing variant — safe to call when capacity is unknown up front. Returns 1 on success, 0 on alloc failure.
template <typename T>
int PushBackGrow(MArray<T> *array, T element) {
    MArrayEnsureCapacity(array, array->count + 1);
    if (!array->data) return 0;
    array->data[array->count] = element;
    array->count++;
    return 1;
}

template <typename T>
inline void RemoveAtIndexBySwap(MArray<T> *array, uint32 index) {
    ASSERT(index < array->count);
    if (index != array->count - 1) {
        array->data[index] = array->data[array->count - 1];
    }
    array->count--;
}

template <typename T>
inline T Last(MArray<T> *array) {
    ASSERT(array->count > 0);
    return array->data[array->count - 1];
}

inline void *AllocCleared(int32 size) {
    void *d = malloc(size);
    memset(d, 0, size);
    return d;
}

#endif // MY_MEMORY_H
