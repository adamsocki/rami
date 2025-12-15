#ifndef MODEL_CACHE_H
#define MODEL_CACHE_H

#include "../gltf_loader.h"
#include "../math_util.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_CACHED_MODELS 128
#define MODEL_CACHE_PATH_LEN 256

struct ModelDrawItem {
    int32_t mesh_index;   // Vulkan mesh index
    mat4 node_transform;  // glTF node world transform (column-major)
};

void InitModelCache(void);
void ClearModelCache(void);

// Loads and caches a glTF model from a path relative to `assets/` (e.g. "models/Duck.glb").
// Returns 1 if the model is available (loaded or already cached), 0 if load failed.
int GetOrLoadModel(const char* model_path, const struct GLTFModel** out_model);

// Gets per-node draw items for a glTF model (one item per mesh primitive instance in the default scene).
// Returns 1 if draw items are available, 0 if load failed.
int GetOrLoadModelDrawItems(const char* model_path, const struct ModelDrawItem** out_items, uint32_t* out_count);

#ifdef __cplusplus
}
#endif

#endif
