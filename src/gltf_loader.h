#ifndef GLTF_LOADER_H
#define GLTF_LOADER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Result structure for loaded glTF model
struct GLTFModel {
    int32_t* mesh_indices;      // Array of mesh indices in VulkanContext
    uint32_t mesh_count;
    int32_t* material_indices;  // Array of material indices in VulkanContext
    uint32_t material_count;
    int32_t* texture_indices;        // sRGB texture indices (base color)
    int32_t* texture_indices_linear; // linear texture indices (metal/rough/normal)
    uint32_t texture_count;
};

// Load a glTF/glb file and create meshes, materials, and textures
// Returns 1 on success, 0 on failure
// The result struct will be populated with indices into the VulkanContext arrays
int LoadGLTF(const char* filepath, struct GLTFModel* result);

// Free the model's index arrays (does not destroy the GPU resources)
void FreeGLTFModel(struct GLTFModel* model);

// Destroy all GPU resources associated with a loaded model
void DestroyGLTFModel(struct GLTFModel* model);

#ifdef __cplusplus
}
#endif

#endif // GLTF_LOADER_H
