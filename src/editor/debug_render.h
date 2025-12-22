#ifndef DEBUG_RENDER_H
#define DEBUG_RENDER_H

#include <vulkan/vulkan.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_DEBUG_LINES 10000
#define MAX_DEBUG_VERTICES (MAX_DEBUG_LINES * 2)

// Debug line vertex (position + color)
struct DebugLineVertex {
    float position[3];
    float color[3];
};

// Debug renderer state
struct DebugRenderer {
    // Vulkan resources
    VkBuffer vertex_buffer;
    VkDeviceMemory vertex_buffer_memory;
    VkPipeline pipeline;
    VkPipelineLayout pipeline_layout;

    // CPU-side vertex data
    struct DebugLineVertex* vertices;
    uint32_t vertex_count;
    uint32_t vertex_capacity;

    // State
    int initialized;
};

// Global debug renderer
extern struct DebugRenderer g_debug_renderer;

// Initialization / cleanup
void InitDebugRenderer(VkDevice device, VkPhysicalDevice physical_device,
                       VkRenderPass render_pass, VkDescriptorSetLayout global_layout);
void CleanupDebugRenderer(VkDevice device);

// Begin/end frame for debug drawing
void BeginDebugFrame(void);
void EndDebugFrame(void);

// Add debug primitives
void AddDebugLine(const float* start, const float* end, const float* color);
void AddDebugLineRGB(float x1, float y1, float z1, float x2, float y2, float z2,
                     float r, float g, float b);

// Higher-level debug primitives
void AddDebugGrid(float size, float spacing);
void AddDebugAxes(const float* position, float length);
void AddDebugAxesRotated(const float* position, const float* euler_radians, float length);
void AddDebugBox(const float* center, const float* half_extents, const float* color);
void AddDebugSphere(const float* center, float radius, const float* color, int segments);
void AddDebugFrustum(const float* view_matrix, const float* proj_matrix, const float* color);

// Entity markers
void AddEntityOriginMarker(struct LEEntity* entity, struct TransformComponent* transform, float marker_size);
void AddAllEntityOriginMarkers(struct LevelData* level, struct LEEntityHandle selected_entity_handle, float marker_size);

// Render all queued debug lines
void RenderDebugLines(VkCommandBuffer cmd, const float* view_proj_matrix);

// Check if debug renderer is ready
int IsDebugRendererInitialized(void);

#ifdef __cplusplus
}
#endif

#endif // DEBUG_RENDER_H
