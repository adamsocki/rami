#ifndef VULKAN_H
#define VULKAN_H

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define MAX_FRAMES_IN_FLIGHT 2
#define MAX_MESHES 256
#define MAX_TEXTURES 256
#define MAX_MATERIALS 128
#define MAX_INSTANCES 10000

// Include math_util for mat4
#include "math_util.h"

// Instance data for instanced rendering
// Model matrix is passed as 4 vec4s (mat4), plus color
struct InstanceData {
    mat4 model;           // 64 bytes
    float color[4];       // 16 bytes
    int32_t material_id;  // 4 bytes
    int32_t padding[3];   // 12 bytes padding to align to 96 bytes
};

// Vertex structure with position, normal, tangent, UV, and fallback color
struct Vertex {
    float position[3];
    float normal[3];
    float tangent[4];  // xyz + handedness (w)
    float uv[2];
    float color[3];  // fallback when no texture
};

// Mesh structure holding GPU buffers for a single mesh
struct Mesh {
    VkBuffer vertex_buffer;
    VkDeviceMemory vertex_buffer_memory;
    VkBuffer index_buffer;
    VkDeviceMemory index_buffer_memory;
    uint32_t vertex_count;
    uint32_t index_count;
    int32_t material_index;  // -1 if no material
};

// Texture structure for GPU texture resources
struct Texture {
    VkImage image;
    VkDeviceMemory memory;
    VkImageView view;
    VkSampler sampler;
    uint32_t width;
    uint32_t height;
};

struct CubemapTexture {
    VkImage image;
    VkDeviceMemory memory;
    VkImageView view;
    VkSampler sampler;
    uint32_t size;
    uint32_t mip_levels;
};

struct RenderTarget {
    VkImage image;
    VkDeviceMemory memory;
    VkImageView view;
    VkImage depth_image;
    VkDeviceMemory depth_memory;
    VkImageView depth_view;
    VkFramebuffer framebuffer;
    VkDescriptorSet descriptor_set;
    uint32_t width;
    uint32_t height;
};

// PBR Material structure
struct PBRMaterial {
    int32_t base_color_texture_index;         // index into textures array, -1 if none
    int32_t metallic_roughness_texture_index; // index into textures array, -1 if none
    int32_t normal_texture_index;             // index into textures array, -1 if none
    float base_color_factor[4];
    float metallic_factor;
    float roughness_factor;
    int alpha_mode;                           // 0=opaque, 1=mask, 2=blend
    float alpha_cutoff;
    VkBuffer uniform_buffer;
    VkDeviceMemory uniform_memory;
    VkDescriptorSet descriptor_set;           // per-material descriptor set
};

struct VulkanContext {
    VkInstance instance;
    VkDebugUtilsMessengerEXT debug_messenger;
    VkPhysicalDevice physical_device;
    VkDevice device;
    VkQueue graphics_queue;
    VkQueue present_queue;
    VkSurfaceKHR surface;
    VkSwapchainKHR swapchain;
    VkImage* swapchain_images;
    VkImageView* swapchain_image_views;
    VkFormat swapchain_image_format;
    VkExtent2D swapchain_extent;
    VkRenderPass render_pass;
    VkPipelineLayout pipeline_layout;
    VkPipeline graphics_pipeline;
    VkPipeline graphics_pipeline_transparent;
    VkFramebuffer* swapchain_framebuffers;
    VkCommandPool command_pool;
    VkCommandBuffer* command_buffers;
    VkSemaphore* image_available_semaphores;
    VkSemaphore* render_finished_semaphores;
    VkFence* in_flight_fences;
    uint32_t current_frame;

    // Legacy vertex and index buffers (default cube)
    VkBuffer vertex_buffer;
    VkDeviceMemory vertex_buffer_memory;
    VkBuffer index_buffer;
    VkDeviceMemory index_buffer_memory;
    uint32_t vertex_count;
    uint32_t index_count;

    // Mesh system
    struct Mesh meshes[MAX_MESHES];
    uint32_t mesh_count;
    int32_t default_cube_mesh_index;  // index of the default cube mesh

    // Texture system
    struct Texture textures[MAX_TEXTURES];
    uint32_t texture_count;
    struct Texture default_white_texture;  // 1x1 white texture for fallback
    struct Texture default_normal_texture; // 1x1 flat normal texture for fallback
    struct CubemapTexture env_prefiltered_cubemap;  // prefiltered environment cubemap for IBL
    struct CubemapTexture env_irradiance_cubemap;   // diffuse irradiance cubemap for IBL
    struct Texture brdf_lut_texture;                // BRDF LUT for IBL

    // Material system
    struct PBRMaterial materials[MAX_MATERIALS];
    uint32_t material_count;
    
    // Descriptor pool and layouts for PBR materials
    VkDescriptorPool descriptor_pool;
    VkDescriptorSetLayout material_descriptor_set_layout;
    VkDescriptorSet default_descriptor_set;  // Default descriptor set using white texture
    VkBuffer default_material_uniform_buffer;
    VkDeviceMemory default_material_uniform_memory;

    // Lighting UBO (frame-global, set 1)
    VkDescriptorPool lighting_descriptor_pool;
    VkDescriptorSetLayout lighting_descriptor_set_layout;
    VkDescriptorSet lighting_descriptor_sets[MAX_FRAMES_IN_FLIGHT];
    VkBuffer lighting_uniform_buffers[MAX_FRAMES_IN_FLIGHT];
    VkDeviceMemory lighting_uniform_memories[MAX_FRAMES_IN_FLIGHT];
    void* lighting_ubo_mapped[MAX_FRAMES_IN_FLIGHT];
    uint32_t lighting_ubo_uploaded_version[MAX_FRAMES_IN_FLIGHT];

    // IBL resources (set 2)
    VkDescriptorPool ibl_descriptor_pool;
    VkDescriptorSetLayout ibl_descriptor_set_layout;
    VkDescriptorSet ibl_descriptor_set;

    // Instance buffer for batched rendering
    VkBuffer instance_buffer;
    VkDeviceMemory instance_buffer_memory;
    VkBuffer instance_staging_buffer;
    VkDeviceMemory instance_staging_memory;
    struct InstanceData* instance_data_mapped;  // Mapped pointer for CPU updates
    uint32_t instance_capacity;
    uint32_t instance_count;

    // Depth buffer
    VkImage depth_image;
    VkDeviceMemory depth_image_memory;
    VkImageView depth_image_view;

    VkRenderPass preview_render_pass;
    VkSampler preview_sampler;

    int enable_validation_layers;
    const char** validation_layers;
    uint32_t validation_layer_count;
    const char** device_extensions;
    uint32_t device_extension_count;
};

#ifdef __cplusplus
extern "C" {
#endif

// Core Vulkan functions
int InitVulkan(GLFWwindow* window, int width, int height);
void CleanupVulkan();
void DrawFrame();
void RecreateSwapchain();

// Render target utilities (offscreen rendering)
int CreateRenderTarget(struct RenderTarget* target, uint32_t width, uint32_t height);
void DestroyRenderTarget(struct RenderTarget* target);
int RenderSceneToTarget(const float* view_matrix, const float* projection_matrix,
                        const float* camera_pos, struct RenderTarget* target);

// Buffer utilities
void CreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer* buffer, VkDeviceMemory* buffer_memory);
void CopyBuffer(VkBuffer src_buffer, VkBuffer dst_buffer, VkDeviceSize size);

// Mesh management
int32_t CreateMesh(const struct Vertex* vertices, uint32_t vertex_count, const uint32_t* indices, uint32_t index_count, int32_t material_index);
void DestroyMesh(int32_t mesh_index);
struct Mesh* GetMesh(int32_t mesh_index);

// Texture management  
int32_t CreateTexture(const unsigned char* pixels, uint32_t width, uint32_t height, uint32_t channels);
int32_t CreateTextureWithFormat(const unsigned char* pixels, uint32_t width, uint32_t height, uint32_t channels,
                                VkFormat format);
int32_t CreateTextureFromFile(const char* filepath);
void DestroyTexture(int32_t texture_index);
struct Texture* GetTexture(int32_t texture_index);

// Material management
int32_t CreatePBRMaterial(int32_t base_color_tex, int32_t metallic_roughness_tex, int32_t normal_tex,
                          const float* base_color_factor, float metallic, float roughness,
                          int alpha_mode, float alpha_cutoff);
void DestroyMaterial(int32_t material_index);
struct PBRMaterial* GetMaterial(int32_t material_index);

// Access to Vulkan context (for external modules like gltf_loader)
struct VulkanContext* GetVulkanContext(void);

// Environment IBL management
int SetEnvironmentPrefilteredFromDirectory(const char* dir_path);
void ResetEnvironmentPrefiltered(void);

// Instance buffer management
void BeginInstanceBatch(void);
void AddInstance(const mat4 model, const float* color, int32_t material_id);
void EndInstanceBatch(void);
uint32_t GetInstanceCount(void);
struct InstanceData* GetInstanceData(void);

#ifdef __cplusplus
}
#endif

#endif
