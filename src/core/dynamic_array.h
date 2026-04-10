#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <string.h>
#include <assert.h>

#include "types.h"
#include "my_memory.h"

#ifndef ASSERT
#define ASSERT(...) assert(__VA_ARGS__)
#endif

// -----------------------------------------------------------------------------
// Min helper (avoids pulling in all of math.h just for RemoveAtIndex)
// -----------------------------------------------------------------------------

template <typename T>
inline T Min(T a, T b) { return a < b ? a : b; }

// -----------------------------------------------------------------------------
// ArrayChunk — node in the chunked linked-list backing DynamicArray
// -----------------------------------------------------------------------------

struct ArrayChunk {
    ArrayChunk *nextChunk;
    uint8       data[1];   // accessed via pointer arithmetic; [1] avoids zero-length array extension
};

// -----------------------------------------------------------------------------
// DynamicArray_Untyped — C-compatible (no templates), manual elementSize.
// Useful in .c files or when T is not known at compile time.
// -----------------------------------------------------------------------------

struct DynamicArray_Untyped {
    MAllocator *allocator;
    uint32      count;
    uint32      elementsPerChunk;
    uint32      chunkCount;
    ArrayChunk *headChunk;
    ArrayChunk *tailChunk;
};

inline void DynamicArrayAllocateChunk(DynamicArray_Untyped *array, uint32 elementSize) {
    ArrayChunk *newChunk = (ArrayChunk *)AllocateMem(array->allocator,
        sizeof(ArrayChunk) + (array->elementsPerChunk * elementSize));
    newChunk->nextChunk = NULL;

    if (array->headChunk == NULL) {
        array->headChunk = newChunk;
        array->tailChunk = newChunk;
    } else {
        array->tailChunk->nextChunk = newChunk;
        array->tailChunk = newChunk;
    }
    array->chunkCount++;
}

inline void *DynamicArrayGetData(DynamicArray_Untyped const *array, int32 elementSize, int32 index) {
    s32 chunkIndex = index / array->elementsPerChunk;
    ArrayChunk *chunk = array->headChunk;
    for (int32 i = 0; i < chunkIndex; i++) {
        chunk = chunk->nextChunk;
    }
    return (uint8 *)chunk->data + (elementSize * (index % array->elementsPerChunk));
}

inline ArrayChunk *GetNthChunk(DynamicArray_Untyped const *array, int32 index) {
    ArrayChunk *chunk = array->headChunk;
    int32 count = 0;
    while (count < index) {
        chunk = chunk->nextChunk;
        count++;
        if (chunk == NULL) { return NULL; }
    }
    return chunk;
}

inline void DynamicArrayEnsureCapacity(DynamicArray_Untyped *array, uint32 elementSize, uint32 capacity) {
    if (array->elementsPerChunk == 0) { array->elementsPerChunk = 8; }

    if (array->chunkCount * array->elementsPerChunk < capacity) {
        uint32 chunksToAdd = ((capacity / array->elementsPerChunk) - array->chunkCount) + 1;
        for (uint32 i = 0; i < chunksToAdd; i++) {
            DynamicArrayAllocateChunk(array, elementSize);
        }
    }
}

inline uint32 PushBack(DynamicArray_Untyped *array, u32 size, void *data) {
    DynamicArrayEnsureCapacity(array, size, array->count + 1);
    uint32 index = array->count++;
    void *ptr = DynamicArrayGetData(array, size, index);
    memcpy(ptr, data, size);
    return index;
}

inline void *PushBackPtr(DynamicArray_Untyped *array, u32 size) {
    DynamicArrayEnsureCapacity(array, size, array->count + 1);
    uint32 index = array->count++;
    void *ptr = DynamicArrayGetData(array, size, index);
    memset(ptr, 0, size);
    return ptr;
}

inline DynamicArray_Untyped MakeDynamicArray(MAllocator *allocator, uint32 size,
                                              uint32 elementsPerChunk, uint32 chunkCount = 1) {
    DynamicArray_Untyped array = {};
    array.allocator = allocator;
    if (elementsPerChunk == 0) { elementsPerChunk = 1; }
    array.elementsPerChunk = elementsPerChunk;
    DynamicArrayEnsureCapacity(&array, size, chunkCount * elementsPerChunk);
    return array;
}

// -----------------------------------------------------------------------------
// DynamicArray<T> — typed chunked linked-list array.
// Good for: entity lists, event queues, undo stacks, asset lists.
// Prefer MArray<T> for hot-path component data that needs cache-friendly access.
// -----------------------------------------------------------------------------

template <typename T>
struct DynamicArray {
    MAllocator *allocator;
    uint32      count;
    uint32      elementsPerChunk;
    uint32      capacity;
    uint32      chunkCount;
    ArrayChunk *headChunk;
    ArrayChunk *tailChunk;

    inline T& operator[](const int index) const {
        ASSERT(index < (int)count);
        s32 chunkIndex = index / elementsPerChunk;
        ArrayChunk *chunk = headChunk;
        for (int32 i = 0; i < chunkIndex; i++) { chunk = chunk->nextChunk; }
        return *(T *)(chunk->data + (sizeof(T) * (index % elementsPerChunk)));
    }
};

template <typename T>
void DynamicArrayAllocateChunk(DynamicArray<T> *array) {
    ArrayChunk *newChunk = (ArrayChunk *)AllocateMem(array->allocator,
        sizeof(ArrayChunk) + (array->elementsPerChunk * sizeof(T)));
    newChunk->nextChunk = NULL;

    if (array->headChunk == NULL) {
        array->headChunk = newChunk;
        array->tailChunk = newChunk;
    } else {
        array->tailChunk->nextChunk = newChunk;
        array->tailChunk = newChunk;
    }
    array->chunkCount++;
}

template <typename T>
void DynamicArrayEnsureCapacity(DynamicArray<T> *array, uint32 capacity) {
    ASSERT(array->allocator != NULL);
    ASSERT(array->elementsPerChunk > 0);

    if (array->chunkCount * array->elementsPerChunk < capacity) {
        uint32 chunksToAdd = ((capacity / array->elementsPerChunk) - array->chunkCount) + 1;
        for (uint32 i = 0; i < chunksToAdd; i++) { DynamicArrayAllocateChunk(array); }
    }
    array->capacity = array->chunkCount * array->elementsPerChunk;
}

template <typename T>
inline DynamicArray<T> MakeDynamicArray(MAllocator *allocator, uint32 elementsPerChunk,
                                         uint32 chunkCount = 1) {
    DynamicArray<T> array = {};
    array.allocator        = allocator;
    array.elementsPerChunk = elementsPerChunk;
    DynamicArrayEnsureCapacity(&array, chunkCount * elementsPerChunk);
    return array;
}

template <typename T>
inline void DeallocateDynamicArray(DynamicArray<T> *array) {
    ArrayChunk *chunk = array->headChunk;
    while (chunk != NULL) {
        ArrayChunk *next = chunk->nextChunk;
        DeallocateMem(array->allocator, chunk);
        chunk = next;
    }
}

template <typename T>
inline uint32 PushBack(DynamicArray<T> *array, T elem) {
    DynamicArrayEnsureCapacity(array, array->count + 1);
    uint32 index = array->count++;
    (*array)[index] = elem;
    return index;
}

template <typename T>
inline T *PushBackPtr(DynamicArray<T> *array) {
    DynamicArrayEnsureCapacity(array, array->count + 1);
    uint32 index = array->count++;
    T *result = &(*array)[index];
    memset(result, 0, sizeof(T));
    return result;
}

template <typename T>
inline void PushBackUnique(DynamicArray<T> *array, T elem) {
    if (!Contains(array, elem)) { PushBack(array, elem); }
}

template <typename T>
inline bool PopBack(DynamicArray<T> *array, T *element = NULL) {
    if (array->count == 0) { return false; }
    if (element != NULL) { *element = (*array)[array->count - 1]; }
    array->count--;
    return true;
}

template <typename T>
inline bool PopFront(DynamicArray<T> *array, T *element = NULL) {
    if (array->count == 0) { return false; }
    if (element != NULL) { *element = (*array)[0]; }
    RemoveAtIndex(array, 0);
    return true;
}

template <typename T>
inline void DynamicArrayClear(DynamicArray<T> *array) {
    array->count = 0;
}

template <typename T>
inline void DynamicArrayClearToCount(DynamicArray<T> *array, uint32 count) {
    DynamicArrayEnsureCapacity(array, count);
    ArrayChunk *chunk = array->headChunk;
    while (chunk != NULL) {
        memset(chunk->data, 0, array->elementsPerChunk * sizeof(T));
        chunk = chunk->nextChunk;
    }
    array->count = count;
}

template <typename T>
inline void ExtendDynamicArray(DynamicArray<T> *array, DynamicArray<T> from) {
    for (uint32 i = 0; i < from.count; i++) { PushBack(array, from[i]); }
}

template <typename T>
inline void InsertAtIndex(DynamicArray<T> *array, uint32 index, T element) {
    ASSERT(index <= array->count);
    ASSERT(array->elementsPerChunk != 0);
    DynamicArrayEnsureCapacity(array, array->count + 1);
    array->count++;
    for (int i = (int)array->count - 1; i > (int)index; i--) {
        (*array)[i] = (*array)[i - 1];
    }
    (*array)[index] = element;
}

template <typename T>
inline ArrayChunk *GetNthChunk(DynamicArray<T> *array, int32 index) {
    ArrayChunk *chunk = array->headChunk;
    int32 count = 0;
    while (count < index) {
        chunk = chunk->nextChunk;
        count++;
        if (chunk == NULL) { return NULL; }
    }
    return chunk;
}

template <typename T>
inline void RemoveAtIndex(DynamicArray<T> *array, uint32 index) {
    ASSERT(index < array->count);
    ASSERT(array->elementsPerChunk != 0);
    ASSERT(array->chunkCount > 0);

    if (index == array->count - 1) { array->count--; return; }

    uint32 firstChunkIndex = index / array->elementsPerChunk;
    uint32 lastChunkIndex  = Min(array->count / array->elementsPerChunk, array->chunkCount);

    {
        uint32 indexInChunk      = index % array->elementsPerChunk;
        uint32 elementsInChunk   = firstChunkIndex < lastChunkIndex
            ? array->elementsPerChunk
            : (array->count % array->elementsPerChunk);
        uint32 elementsToMove    = elementsInChunk - indexInChunk - 1;

        if (elementsToMove > 0) {
            ArrayChunk *chunk = GetNthChunk(array, firstChunkIndex);
            memmove(chunk->data + sizeof(T) * indexInChunk,
                    chunk->data + sizeof(T) * (indexInChunk + 1),
                    sizeof(T) * elementsToMove);
        }
    }

    for (uint32 chunkIndex = firstChunkIndex + 1; chunkIndex <= lastChunkIndex; chunkIndex++) {
        ArrayChunk *prevChunk = GetNthChunk(array, chunkIndex - 1);
        ArrayChunk *chunk     = GetNthChunk(array, chunkIndex);

        uint32 elementsInChunk = chunkIndex < lastChunkIndex
            ? array->elementsPerChunk
            : (array->count % array->elementsPerChunk);

        if (elementsInChunk == 0) { break; }

        memcpy(prevChunk->data + sizeof(T) * (array->elementsPerChunk - 1),
               chunk->data, sizeof(T));
        memmove(chunk->data, chunk->data + sizeof(T), sizeof(T) * (elementsInChunk - 1));
    }

    array->count--;
}

template <typename T>
inline void RemoveAtIndexBySwap(DynamicArray<T> *array, uint32 index) {
    ASSERT(index < array->count);
    ASSERT(array->elementsPerChunk != 0);
    if (index != array->count - 1) { (*array)[index] = (*array)[array->count - 1]; }
    array->count--;
}

template <typename T>
inline bool Contains(DynamicArray<T> *array, T element, uint32 *index = NULL) {
    for (uint32 i = 0; i < array->count; i++) {
        if ((*array)[i] == element) {
            if (index != NULL) { *index = i; }
            return true;
        }
    }
    return false;
}

template <typename T>
inline T Last(DynamicArray<T> *array) {
    ASSERT(array->count > 0);
    return (*array)[array->count - 1];
}

template <typename T>
inline T *LastPtr(DynamicArray<T> *array) {
    ASSERT(array->count > 0);
    return &(*array)[array->count - 1];
}

template <typename T>
inline void RemoveLast(DynamicArray<T> *array) {
    ASSERT(array->count > 0);
    RemoveAtIndex(array, array->count - 1);
}

// Copies all elements into a flat contiguous buffer. Buffer must be at least
// array->count * sizeof(T) bytes.
template <typename T>
inline void CopyDynamicArrayIntoBuffer(DynamicArray<T> *array, void *buffer) {
    uint32      remaining = array->count;
    ArrayChunk *chunk     = array->headChunk;

    while (chunk != NULL && remaining > 0) {
        uint32 elementsInChunk = remaining >= array->elementsPerChunk
            ? array->elementsPerChunk
            : remaining;
        memcpy(buffer, chunk->data, sizeof(T) * elementsInChunk);
        buffer    = (uint8 *)buffer + sizeof(T) * elementsInChunk;
        remaining -= elementsInChunk;
        chunk      = chunk->nextChunk;
    }
}

#endif // DYNAMIC_ARRAY_H
