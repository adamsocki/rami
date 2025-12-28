#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef RAMI_HAS_KTX
#include <ktx.h>
#include <ktxvulkan.h>
#endif

#include "vulkan.h"
#include "log.h"
#include "math_util.h"
#include "entity.h"
#include "rami.h"
#include "imgui_integration.h"
#include "../external/imgui/backends/imgui_impl_vulkan.h"
#include "editor/editor_state.h"
#include "editor/debug_render.h"
#include "editor/camera_preview_manager.h"
#include "systems/camera_system.h"
#include "systems/light_system.h"
#include "core/model_cache.h"
#include "core/entity_hierarchy.h"
#include "../external/stb_image.h"

// Cube vertices with position, normal, tangent, UV, and color
// Each face has its own vertices for proper normals
static const struct Vertex cube_vertices[] = {
    // Back face (normal: 0, 0, -1)
    {{-0.5f, -0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {0.0f, 0.0f}, {0.8f, 0.2f, 0.2f}},
    {{ 0.5f, -0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {1.0f, 0.0f}, {0.8f, 0.2f, 0.2f}},
    {{ 0.5f,  0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {1.0f, 1.0f}, {0.8f, 0.2f, 0.2f}},
    {{-0.5f,  0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {0.0f, 1.0f}, {0.8f, 0.2f, 0.2f}},
    // Front face (normal: 0, 0, 1)
    {{-0.5f, -0.5f,  0.5f}, { 0.0f,  0.0f,  1.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {0.0f, 0.0f}, {0.2f, 0.8f, 0.2f}},
    {{ 0.5f, -0.5f,  0.5f}, { 0.0f,  0.0f,  1.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {1.0f, 0.0f}, {0.2f, 0.8f, 0.2f}},
    {{ 0.5f,  0.5f,  0.5f}, { 0.0f,  0.0f,  1.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {1.0f, 1.0f}, {0.2f, 0.8f, 0.2f}},
    {{-0.5f,  0.5f,  0.5f}, { 0.0f,  0.0f,  1.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {0.0f, 1.0f}, {0.2f, 0.8f, 0.2f}},
    // Left face (normal: -1, 0, 0)
    {{-0.5f, -0.5f, -0.5f}, {-1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f,  1.0f}, {0.0f, 0.0f}, {0.2f, 0.2f, 0.8f}},
    {{-0.5f, -0.5f,  0.5f}, {-1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f,  1.0f}, {1.0f, 0.0f}, {0.2f, 0.2f, 0.8f}},
    {{-0.5f,  0.5f,  0.5f}, {-1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f,  1.0f}, {1.0f, 1.0f}, {0.2f, 0.2f, 0.8f}},
    {{-0.5f,  0.5f, -0.5f}, {-1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f,  1.0f}, {0.0f, 1.0f}, {0.2f, 0.2f, 0.8f}},
    // Right face (normal: 1, 0, 0)
    {{ 0.5f, -0.5f, -0.5f}, { 1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f, -1.0f}, {0.0f, 0.0f}, {0.8f, 0.8f, 0.2f}},
    {{ 0.5f, -0.5f,  0.5f}, { 1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f, -1.0f}, {1.0f, 0.0f}, {0.8f, 0.8f, 0.2f}},
    {{ 0.5f,  0.5f,  0.5f}, { 1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f, -1.0f}, {1.0f, 1.0f}, {0.8f, 0.8f, 0.2f}},
    {{ 0.5f,  0.5f, -0.5f}, { 1.0f,  0.0f,  0.0f}, { 0.0f, 0.0f, 1.0f, -1.0f}, {0.0f, 1.0f}, {0.8f, 0.8f, 0.2f}},
    // Bottom face (normal: 0, -1, 0)
    {{-0.5f, -0.5f, -0.5f}, { 0.0f, -1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {0.0f, 0.0f}, {0.8f, 0.2f, 0.8f}},
    {{ 0.5f, -0.5f, -0.5f}, { 0.0f, -1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {1.0f, 0.0f}, {0.8f, 0.2f, 0.8f}},
    {{ 0.5f, -0.5f,  0.5f}, { 0.0f, -1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {1.0f, 1.0f}, {0.8f, 0.2f, 0.8f}},
    {{-0.5f, -0.5f,  0.5f}, { 0.0f, -1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f,  1.0f}, {0.0f, 1.0f}, {0.8f, 0.2f, 0.8f}},
    // Top face (normal: 0, 1, 0)
    {{-0.5f,  0.5f, -0.5f}, { 0.0f,  1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {0.0f, 0.0f}, {0.2f, 0.8f, 0.8f}},
    {{ 0.5f,  0.5f, -0.5f}, { 0.0f,  1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {1.0f, 0.0f}, {0.2f, 0.8f, 0.8f}},
    {{ 0.5f,  0.5f,  0.5f}, { 0.0f,  1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {1.0f, 1.0f}, {0.2f, 0.8f, 0.8f}},
    {{-0.5f,  0.5f,  0.5f}, { 0.0f,  1.0f,  0.0f}, { 1.0f, 0.0f, 0.0f, -1.0f}, {0.0f, 1.0f}, {0.2f, 0.8f, 0.8f}},
};

// Cube indices (36 indices for 12 triangles, 2 per face)
// Updated for 24 vertices (4 per face with proper normals)
static const uint32_t cube_indices[] = {
    // Back face
    0, 1, 2,  2, 3, 0,
    // Front face
    4, 6, 5,  6, 4, 7,
    // Left face
    8, 9, 10,  10, 11, 8,
    // Right face
    12, 14, 13,  14, 12, 15,
    // Bottom face
    16, 18, 17,  18, 16, 19,
    // Top face
    20, 21, 22,  22, 23, 20
};

static struct VulkanContext* vk_ctx = NULL;

static const char* validation_layers[] = {
    "VK_LAYER_KHRONOS_validation"
};

static const char* device_extensions[] = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME
};

static void normalize_or_default(float* v, const float* fallback) {
    float len2 = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
    if (len2 > 0.000001f) {
        float inv_len = 1.0f / sqrtf(len2);
        v[0] *= inv_len;
        v[1] *= inv_len;
        v[2] *= inv_len;
    } else {
        v[0] = fallback[0];
        v[1] = fallback[1];
        v[2] = fallback[2];
    }
}

static void rotation_to_forward(const float* rotation, float* out_dir) {
    if (!rotation || !out_dir) return;

    float pitch = rotation[0];
    float yaw = rotation[1];

    out_dir[0] = cosf(yaw) * cosf(pitch);
    out_dir[1] = sinf(pitch);
    out_dir[2] = sinf(yaw) * cosf(pitch);

    {
        float fallback[3] = {0.0f, -1.0f, 0.0f};
        normalize_or_default(out_dir, fallback);
    }
}

static void build_light_basis(const float* forward, float* right, float* up) {
    float world_up[3] = {0.0f, 1.0f, 0.0f};
    if (fabsf(Vec3Dot(forward, world_up)) > 0.9f) {
        world_up[0] = 1.0f;
        world_up[1] = 0.0f;
        world_up[2] = 0.0f;
    }

    Vec3Cross(world_up, forward, right);
    {
        float fallback[3] = {1.0f, 0.0f, 0.0f};
        normalize_or_default(right, fallback);
    }

    Vec3Cross(forward, right, up);
    {
        float fallback[3] = {0.0f, 1.0f, 0.0f};
        normalize_or_default(up, fallback);
    }
}

static void add_debug_cone(const float* origin, const float* forward, float range, float angle, const float* color) {
    if (!origin || !forward || !color) return;
    if (range <= 0.0f || angle <= 0.0001f) return;

    float radius = range * tanf(angle);
    if (radius <= 0.0001f) return;

    float right[3];
    float up[3];
    build_light_basis(forward, right, up);

    float base[3] = {
        origin[0] + forward[0] * range,
        origin[1] + forward[1] * range,
        origin[2] + forward[2] * range
    };

    int segments = 12;
    float two_pi = 6.28318f;
    for (int i = 0; i < segments; i++) {
        float a0 = two_pi * (float)i / (float)segments;
        float a1 = two_pi * (float)(i + 1) / (float)segments;

        float p0[3] = {
            base[0] + right[0] * cosf(a0) * radius + up[0] * sinf(a0) * radius,
            base[1] + right[1] * cosf(a0) * radius + up[1] * sinf(a0) * radius,
            base[2] + right[2] * cosf(a0) * radius + up[2] * sinf(a0) * radius
        };
        float p1[3] = {
            base[0] + right[0] * cosf(a1) * radius + up[0] * sinf(a1) * radius,
            base[1] + right[1] * cosf(a1) * radius + up[1] * sinf(a1) * radius,
            base[2] + right[2] * cosf(a1) * radius + up[2] * sinf(a1) * radius
        };

        AddDebugLine(origin, p0, color);
        AddDebugLine(p0, p1, color);
    }
}

static void add_light_gizmo(const struct LightComponent* light, const struct TransformComponent* transform) {
    if (!light || !transform) return;

    float pos[3] = {transform->position[0], transform->position[1], transform->position[2]};
    float color[3] = {light->color[0], light->color[1], light->color[2]};
    if (!light->enabled) {
        color[0] = 0.3f;
        color[1] = 0.3f;
        color[2] = 0.3f;
    }

    AddDebugSphere(pos, 0.15f, color, 8);

    if (light->type == LightType_Point) {
        if (light->range > 0.0f) {
            AddDebugSphere(pos, light->range, color, 16);
        }
        return;
    }

    float dir[3] = {0.0f, -1.0f, 0.0f};
    rotation_to_forward(transform->rotation, dir);

    float axis_len = (light->type == LightType_Directional) ? 2.5f : 1.5f;
    float tip[3] = {
        pos[0] + dir[0] * axis_len,
        pos[1] + dir[1] * axis_len,
        pos[2] + dir[2] * axis_len
    };
    AddDebugLine(pos, tip, color);

    if (light->type == LightType_Spot && light->range > 0.0f) {
        add_debug_cone(pos, dir, light->range, light->outer_cone_angle, color);
        if (light->inner_cone_angle > 0.0f) {
            float inner_color[3] = {color[0] * 0.6f, color[1] * 0.6f, color[2] * 0.6f};
            add_debug_cone(pos, dir, light->range, light->inner_cone_angle, inner_color);
        }
    }
}

struct LightDebugContext {
    struct LevelData* level;
};

static void add_light_debug_iter(struct LEEntity* entity, struct LEEntityHandle handle, void* user_data) {
    (void)entity;
    struct LightDebugContext* ctx = (struct LightDebugContext*)user_data;
    if (!ctx || !ctx->level) return;

    struct LightComponent* light = GetLELight(&ctx->level->entity_table, &ctx->level->components, handle);
    struct TransformComponent* transform = GetLETransform(&ctx->level->entity_table, &ctx->level->components, handle);
    if (!light || !transform) return;

    add_light_gizmo(light, transform);
}

static void add_light_debug_gizmos(struct LevelData* level) {
    if (!level) return;
    struct LightDebugContext ctx;
    ctx.level = level;
    IterateLEEntitiesWithComponent(&level->entity_table, Component_Light, add_light_debug_iter, &ctx);
}

// Forward declarations
static void create_vertex_buffer(void);
static void create_index_buffer(void);
static uint32_t find_memory_type(uint32_t type_filter, VkMemoryPropertyFlags properties);
static VkFormat find_supported_format(const VkFormat* candidates, uint32_t candidate_count, VkImageTiling tiling, VkFormatFeatureFlags features);
static VkFormat find_depth_format(void);
static void create_descriptor_set_layout(void);
static void create_lighting_descriptor_set_layout(void);
static void create_ibl_descriptor_set_layout(void);
static void create_descriptor_pool(void);
static void create_default_textures(void);
static void create_default_ibl_resources(void);
static void create_default_descriptor_set(void);
static void create_lighting_descriptors(void);
static void create_ibl_descriptor_pool(void);
static void create_ibl_descriptor_set(void);
static void update_ibl_descriptor_set(void);
static void destroy_cubemap(struct CubemapTexture* cubemap);
static void destroy_texture_resource(struct Texture* texture);
static void create_instance_buffer(void);
static void transition_image_layout(VkImage image, VkFormat format, VkImageLayout old_layout, VkImageLayout new_layout);
static void copy_buffer_to_image(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height);
static void update_lighting_ubo(uint32_t frame_index);

static VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(
    VkDebugUtilsMessageSeverityFlagBitsEXT message_severity,
    VkDebugUtilsMessageTypeFlagsEXT message_type,
    const VkDebugUtilsMessengerCallbackDataEXT* callback_data,
    void* user_data) {
    
    if (message_severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        fprintf(stderr, "Validation layer: %s\n", callback_data->pMessage);
    }
    return VK_FALSE;
}

static VkResult CreateDebugUtilsMessengerEXT(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* p_create_info, const VkAllocationCallbacks* p_allocator, VkDebugUtilsMessengerEXT* p_debug_messenger) {
    PFN_vkCreateDebugUtilsMessengerEXT func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
    if (func != NULL) {
        return func(instance, p_create_info, p_allocator, p_debug_messenger);
    } else {
        return VK_ERROR_EXTENSION_NOT_PRESENT;
    }
}

static void DestroyDebugUtilsMessengerEXT(VkInstance instance, VkDebugUtilsMessengerEXT debug_messenger, const VkAllocationCallbacks* p_allocator) {
    PFN_vkDestroyDebugUtilsMessengerEXT func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
    if (func != NULL) {
        func(instance, debug_messenger, p_allocator);
    }
}

static int is_device_suitable(VkPhysicalDevice device) {
    uint32_t queue_family_count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_family_count, NULL);
    
    VkQueueFamilyProperties* queue_families = (VkQueueFamilyProperties*)malloc(queue_family_count * sizeof(VkQueueFamilyProperties));
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_family_count, queue_families);
    
    int graphics_family_found = 0;
    int present_family_found = 0;
    
    for (uint32_t i = 0; i < queue_family_count; i++) {
        if (queue_families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            graphics_family_found = 1;
        }
        
        VkBool32 present_support = 0;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, i, vk_ctx->surface, &present_support);
        if (present_support) {
            present_family_found = 1;
        }
        
        if (graphics_family_found && present_family_found) {
            break;
        }
    }
    
    free(queue_families);
    return graphics_family_found && present_family_found;
}

static void create_instance() {
    VkApplicationInfo app_info = {};
    app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app_info.pApplicationName = "Rami Game";
    app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    app_info.pEngineName = "Rami Engine";
    app_info.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    app_info.apiVersion = VK_API_VERSION_1_0;

    VkInstanceCreateInfo create_info = {};
    create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    create_info.pApplicationInfo = &app_info;
    
#ifdef __APPLE__
    create_info.flags = VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
#endif

    uint32_t glfw_extension_count = 0;
    const char** glfw_extensions = glfwGetRequiredInstanceExtensions(&glfw_extension_count);
    
    const char* extensions[32];
    uint32_t extension_count = glfw_extension_count;
    
    for (uint32_t i = 0; i < glfw_extension_count; i++) {
        extensions[i] = glfw_extensions[i];
    }
    
#ifdef __APPLE__
    extensions[extension_count++] = VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME;
    extensions[extension_count++] = VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME;
#endif
    
    create_info.enabledExtensionCount = extension_count;
    create_info.ppEnabledExtensionNames = extensions;

    if (vk_ctx->enable_validation_layers) {
        create_info.enabledLayerCount = vk_ctx->validation_layer_count;
        create_info.ppEnabledLayerNames = vk_ctx->validation_layers;
    } else {
        create_info.enabledLayerCount = 0;
    }

    VkResult result = vkCreateInstance(&create_info, NULL, &vk_ctx->instance);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "Failed to create Vulkan instance (error: %d)\n", result);
        return;
    }
}

static void setup_debug_messenger() {
    if (!vk_ctx->enable_validation_layers) return;

    VkDebugUtilsMessengerCreateInfoEXT create_info = {};
    create_info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    create_info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    create_info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    create_info.pfnUserCallback = debug_callback;

    if (CreateDebugUtilsMessengerEXT(vk_ctx->instance, &create_info, NULL, &vk_ctx->debug_messenger) != VK_SUCCESS) {
        fprintf(stderr, "Failed to set up debug messenger\n");
    }
}

static void pick_physical_device() {
    uint32_t device_count = 0;
    vkEnumeratePhysicalDevices(vk_ctx->instance, &device_count, NULL);
    
    if (device_count == 0) {
        fprintf(stderr, "Failed to find GPUs with Vulkan support\n");
        return;
    }

    VkPhysicalDevice* devices = (VkPhysicalDevice*)malloc(device_count * sizeof(VkPhysicalDevice));
    vkEnumeratePhysicalDevices(vk_ctx->instance, &device_count, devices);

    for (uint32_t i = 0; i < device_count; i++) {
        if (is_device_suitable(devices[i])) {
            vk_ctx->physical_device = devices[i];
            break;
        }
    }

    if (vk_ctx->physical_device == VK_NULL_HANDLE) {
        fprintf(stderr, "Failed to find a suitable GPU\n");
    }

    free(devices);
}

static uint32_t find_graphics_family() {
    uint32_t queue_family_count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(vk_ctx->physical_device, &queue_family_count, NULL);
    
    VkQueueFamilyProperties* queue_families = (VkQueueFamilyProperties*)malloc(queue_family_count * sizeof(VkQueueFamilyProperties));
    vkGetPhysicalDeviceQueueFamilyProperties(vk_ctx->physical_device, &queue_family_count, queue_families);
    
    uint32_t graphics_family = UINT32_MAX;
    
    for (uint32_t i = 0; i < queue_family_count; i++) {
        if (queue_families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            graphics_family = i;
            break;
        }
    }
    
    free(queue_families);
    return graphics_family;
}

static uint32_t find_present_family() {
    uint32_t queue_family_count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(vk_ctx->physical_device, &queue_family_count, NULL);
    
    VkQueueFamilyProperties* queue_families = (VkQueueFamilyProperties*)malloc(queue_family_count * sizeof(VkQueueFamilyProperties));
    vkGetPhysicalDeviceQueueFamilyProperties(vk_ctx->physical_device, &queue_family_count, queue_families);
    
    uint32_t present_family = UINT32_MAX;
    
    for (uint32_t i = 0; i < queue_family_count; i++) {
        VkBool32 present_support = 0;
        vkGetPhysicalDeviceSurfaceSupportKHR(vk_ctx->physical_device, i, vk_ctx->surface, &present_support);
        if (present_support) {
            present_family = i;
            break;
        }
    }
    
    free(queue_families);
    return present_family;
}

static void create_logical_device() {
    uint32_t graphics_family = find_graphics_family();
    uint32_t present_family = find_present_family();

    VkDeviceQueueCreateInfo queue_create_infos[2];
    float queue_priority = 1.0f;
    
    queue_create_infos[0].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue_create_infos[0].queueFamilyIndex = graphics_family;
    queue_create_infos[0].queueCount = 1;
    queue_create_infos[0].pQueuePriorities = &queue_priority;
    
    queue_create_infos[1].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue_create_infos[1].queueFamilyIndex = present_family;
    queue_create_infos[1].queueCount = 1;
    queue_create_infos[1].pQueuePriorities = &queue_priority;

    VkPhysicalDeviceFeatures device_features = {};

    VkDeviceCreateInfo create_info = {};
    create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    create_info.queueCreateInfoCount = (graphics_family == present_family) ? 1 : 2;
    create_info.pQueueCreateInfos = queue_create_infos;
    create_info.pEnabledFeatures = &device_features;
    create_info.enabledExtensionCount = vk_ctx->device_extension_count;
    create_info.ppEnabledExtensionNames = vk_ctx->device_extensions;

    if (vk_ctx->enable_validation_layers) {
        create_info.enabledLayerCount = vk_ctx->validation_layer_count;
        create_info.ppEnabledLayerNames = vk_ctx->validation_layers;
    } else {
        create_info.enabledLayerCount = 0;
    }

    if (vkCreateDevice(vk_ctx->physical_device, &create_info, NULL, &vk_ctx->device) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create logical device\n");
        return;
    }

    vkGetDeviceQueue(vk_ctx->device, graphics_family, 0, &vk_ctx->graphics_queue);
    vkGetDeviceQueue(vk_ctx->device, present_family, 0, &vk_ctx->present_queue);
}

static void create_surface(GLFWwindow* window) {
    if (glfwCreateWindowSurface(vk_ctx->instance, window, NULL, &vk_ctx->surface) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create window surface\n");
    }
}

static VkSurfaceFormatKHR choose_swap_surface_format(const VkSurfaceFormatKHR* available_formats, uint32_t format_count) {
    for (uint32_t i = 0; i < format_count; i++) {
        if (available_formats[i].format == VK_FORMAT_B8G8R8A8_SRGB && 
            available_formats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            return available_formats[i];
        }
    }
    return available_formats[0];
}

static VkPresentModeKHR choose_swap_present_mode(const VkPresentModeKHR* available_present_modes, uint32_t present_mode_count) {
    for (uint32_t i = 0; i < present_mode_count; i++) {
        if (available_present_modes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
            return available_present_modes[i];
        }
    }
    return VK_PRESENT_MODE_FIFO_KHR;
}

static VkExtent2D choose_swap_extent(const VkSurfaceCapabilitiesKHR* capabilities, int width, int height) {
    if (capabilities->currentExtent.width != UINT32_MAX) {
        return capabilities->currentExtent;
    } else {
        VkExtent2D actual_extent = {
            .width = width < capabilities->minImageExtent.width ? capabilities->minImageExtent.width : 
                     width > capabilities->maxImageExtent.width ? capabilities->maxImageExtent.width : width,
            .height = height < capabilities->minImageExtent.height ? capabilities->minImageExtent.height : 
                      height > capabilities->maxImageExtent.height ? capabilities->maxImageExtent.height : height
        };
        return actual_extent;
    }
}

static void create_swapchain(int width, int height) {
    VkSurfaceCapabilitiesKHR capabilities;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vk_ctx->physical_device, vk_ctx->surface, &capabilities);

    uint32_t format_count;
    vkGetPhysicalDeviceSurfaceFormatsKHR(vk_ctx->physical_device, vk_ctx->surface, &format_count, NULL);
    VkSurfaceFormatKHR* formats = (VkSurfaceFormatKHR*)malloc(format_count * sizeof(VkSurfaceFormatKHR));
    vkGetPhysicalDeviceSurfaceFormatsKHR(vk_ctx->physical_device, vk_ctx->surface, &format_count, formats);

    uint32_t present_mode_count;
    vkGetPhysicalDeviceSurfacePresentModesKHR(vk_ctx->physical_device, vk_ctx->surface, &present_mode_count, NULL);
    VkPresentModeKHR* present_modes = (VkPresentModeKHR*)malloc(present_mode_count * sizeof(VkPresentModeKHR));
    vkGetPhysicalDeviceSurfacePresentModesKHR(vk_ctx->physical_device, vk_ctx->surface, &present_mode_count, present_modes);

    VkSurfaceFormatKHR surface_format = choose_swap_surface_format(formats, format_count);
    VkPresentModeKHR present_mode = choose_swap_present_mode(present_modes, present_mode_count);
    VkExtent2D extent = choose_swap_extent(&capabilities, width, height);

    uint32_t image_count = capabilities.minImageCount + 1;
    if (capabilities.maxImageCount > 0 && image_count > capabilities.maxImageCount) {
        image_count = capabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR create_info = {};
    create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    create_info.surface = vk_ctx->surface;
    create_info.minImageCount = image_count;
    create_info.imageFormat = surface_format.format;
    create_info.imageColorSpace = surface_format.colorSpace;
    create_info.imageExtent = extent;
    create_info.imageArrayLayers = 1;
    create_info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    uint32_t graphics_family = find_graphics_family();
    uint32_t present_family = find_present_family();
    uint32_t queue_family_indices[] = {graphics_family, present_family};

    if (graphics_family != present_family) {
        create_info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        create_info.queueFamilyIndexCount = 2;
        create_info.pQueueFamilyIndices = queue_family_indices;
    } else {
        create_info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    create_info.preTransform = capabilities.currentTransform;
    create_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    create_info.presentMode = present_mode;
    create_info.clipped = VK_TRUE;
    create_info.oldSwapchain = VK_NULL_HANDLE;

    if (vkCreateSwapchainKHR(vk_ctx->device, &create_info, NULL, &vk_ctx->swapchain) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create swap chain\n");
        return;
    }

    vkGetSwapchainImagesKHR(vk_ctx->device, vk_ctx->swapchain, &image_count, NULL);
    vk_ctx->swapchain_images = (VkImage*)malloc(image_count * sizeof(VkImage));
    vkGetSwapchainImagesKHR(vk_ctx->device, vk_ctx->swapchain, &image_count, vk_ctx->swapchain_images);

    vk_ctx->swapchain_image_format = surface_format.format;
    vk_ctx->swapchain_extent = extent;

    free(formats);
    free(present_modes);
}

static void create_image_views() {
    uint32_t swapchain_image_count = 0;
    vkGetSwapchainImagesKHR(vk_ctx->device, vk_ctx->swapchain, &swapchain_image_count, NULL);

    vk_ctx->swapchain_image_views = (VkImageView*)malloc(swapchain_image_count * sizeof(VkImageView));

    for (uint32_t i = 0; i < swapchain_image_count; i++) {
        VkImageViewCreateInfo create_info = {};
        create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        create_info.image = vk_ctx->swapchain_images[i];
        create_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        create_info.format = vk_ctx->swapchain_image_format;
        create_info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        create_info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        create_info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        create_info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
        create_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        create_info.subresourceRange.baseMipLevel = 0;
        create_info.subresourceRange.levelCount = 1;
        create_info.subresourceRange.baseArrayLayer = 0;
        create_info.subresourceRange.layerCount = 1;

        if (vkCreateImageView(vk_ctx->device, &create_info, NULL, &vk_ctx->swapchain_image_views[i]) != VK_SUCCESS) {
            fprintf(stderr, "Failed to create image views\n");
            return;
        }
    }
}

static void create_render_pass() {
    VkAttachmentDescription color_attachment = {};
    color_attachment.format = vk_ctx->swapchain_image_format;
    color_attachment.samples = VK_SAMPLE_COUNT_1_BIT;
    color_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color_attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    color_attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color_attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    color_attachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentDescription depth_attachment = {};
    depth_attachment.format = find_depth_format();
    depth_attachment.samples = VK_SAMPLE_COUNT_1_BIT;
    depth_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth_attachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth_attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depth_attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth_attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depth_attachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference color_attachment_ref = {};
    color_attachment_ref.attachment = 0;
    color_attachment_ref.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkAttachmentReference depth_attachment_ref = {};
    depth_attachment_ref.attachment = 1;
    depth_attachment_ref.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subpass = {};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &color_attachment_ref;
    subpass.pDepthStencilAttachment = &depth_attachment_ref;

    VkSubpassDependency dependency = {};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.srcAccessMask = 0;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    VkAttachmentDescription attachments[] = {color_attachment, depth_attachment};

    VkRenderPassCreateInfo render_pass_info = {};
    render_pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    render_pass_info.attachmentCount = 2;
    render_pass_info.pAttachments = attachments;
    render_pass_info.subpassCount = 1;
    render_pass_info.pSubpasses = &subpass;
    render_pass_info.dependencyCount = 1;
    render_pass_info.pDependencies = &dependency;

    if (vkCreateRenderPass(vk_ctx->device, &render_pass_info, NULL, &vk_ctx->render_pass) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create render pass\n");
        return;
    }
}

static void create_preview_render_pass() {
    VkAttachmentDescription color_attachment = {};
    color_attachment.format = vk_ctx->swapchain_image_format;
    color_attachment.samples = VK_SAMPLE_COUNT_1_BIT;
    color_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color_attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    color_attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color_attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    color_attachment.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    VkAttachmentDescription depth_attachment = {};
    depth_attachment.format = find_depth_format();
    depth_attachment.samples = VK_SAMPLE_COUNT_1_BIT;
    depth_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth_attachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth_attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depth_attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth_attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depth_attachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference color_attachment_ref = {};
    color_attachment_ref.attachment = 0;
    color_attachment_ref.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkAttachmentReference depth_attachment_ref = {};
    depth_attachment_ref.attachment = 1;
    depth_attachment_ref.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subpass = {};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &color_attachment_ref;
    subpass.pDepthStencilAttachment = &depth_attachment_ref;

    VkSubpassDependency dependency = {};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.srcAccessMask = 0;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    VkAttachmentDescription attachments[] = {color_attachment, depth_attachment};

    VkRenderPassCreateInfo render_pass_info = {};
    render_pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    render_pass_info.attachmentCount = 2;
    render_pass_info.pAttachments = attachments;
    render_pass_info.subpassCount = 1;
    render_pass_info.pSubpasses = &subpass;
    render_pass_info.dependencyCount = 1;
    render_pass_info.pDependencies = &dependency;

    if (vkCreateRenderPass(vk_ctx->device, &render_pass_info, NULL, &vk_ctx->preview_render_pass) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create preview render pass\n");
        return;
    }
}

static void create_preview_sampler() {
    VkSamplerCreateInfo sampler_info = {};
    sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sampler_info.magFilter = VK_FILTER_LINEAR;
    sampler_info.minFilter = VK_FILTER_LINEAR;
    sampler_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.anisotropyEnable = VK_FALSE;
    sampler_info.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    sampler_info.unnormalizedCoordinates = VK_FALSE;
    sampler_info.compareEnable = VK_FALSE;
    sampler_info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;

    if (vkCreateSampler(vk_ctx->device, &sampler_info, NULL, &vk_ctx->preview_sampler) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create preview sampler\n");
    }
}

static VkFormat find_supported_format(const VkFormat* candidates, uint32_t candidate_count, VkImageTiling tiling, VkFormatFeatureFlags features) {
    for (uint32_t i = 0; i < candidate_count; i++) {
        VkFormatProperties props;
        vkGetPhysicalDeviceFormatProperties(vk_ctx->physical_device, candidates[i], &props);

        if (tiling == VK_IMAGE_TILING_LINEAR && (props.linearTilingFeatures & features) == features) {
            return candidates[i];
        } else if (tiling == VK_IMAGE_TILING_OPTIMAL && (props.optimalTilingFeatures & features) == features) {
            return candidates[i];
        }
    }

    fprintf(stderr, "Failed to find supported format\n");
    return VK_FORMAT_UNDEFINED;
}

static VkFormat find_depth_format() {
    VkFormat candidates[] = {
        VK_FORMAT_D32_SFLOAT,
        VK_FORMAT_D32_SFLOAT_S8_UINT,
        VK_FORMAT_D24_UNORM_S8_UINT
    };

    return find_supported_format(candidates, 3, VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
}

static void create_image(uint32_t width, uint32_t height, VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage, VkMemoryPropertyFlags properties, VkImage* image, VkDeviceMemory* image_memory) {
    VkImageCreateInfo image_info = {};
    image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    image_info.imageType = VK_IMAGE_TYPE_2D;
    image_info.extent.width = width;
    image_info.extent.height = height;
    image_info.extent.depth = 1;
    image_info.mipLevels = 1;
    image_info.arrayLayers = 1;
    image_info.format = format;
    image_info.tiling = tiling;
    image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    image_info.usage = usage;
    image_info.samples = VK_SAMPLE_COUNT_1_BIT;
    image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateImage(vk_ctx->device, &image_info, NULL, image) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create image\n");
        return;
    }

    VkMemoryRequirements mem_requirements;
    vkGetImageMemoryRequirements(vk_ctx->device, *image, &mem_requirements);

    VkMemoryAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = mem_requirements.size;
    alloc_info.memoryTypeIndex = find_memory_type(mem_requirements.memoryTypeBits, properties);

    if (vkAllocateMemory(vk_ctx->device, &alloc_info, NULL, image_memory) != VK_SUCCESS) {
        fprintf(stderr, "Failed to allocate image memory\n");
        return;
    }

    vkBindImageMemory(vk_ctx->device, *image, *image_memory, 0);
}

static VkImageView create_image_view(VkImage image, VkFormat format, VkImageAspectFlags aspect_flags) {
    VkImageViewCreateInfo view_info = {};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = image;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view_info.format = format;
    view_info.subresourceRange.aspectMask = aspect_flags;
    view_info.subresourceRange.baseMipLevel = 0;
    view_info.subresourceRange.levelCount = 1;
    view_info.subresourceRange.baseArrayLayer = 0;
    view_info.subresourceRange.layerCount = 1;

    VkImageView image_view;
    if (vkCreateImageView(vk_ctx->device, &view_info, NULL, &image_view) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create image view\n");
        return VK_NULL_HANDLE;
    }

    return image_view;
}

static void create_depth_resources() {
    VkFormat depth_format = find_depth_format();

    create_image(vk_ctx->swapchain_extent.width, vk_ctx->swapchain_extent.height, depth_format,
                 VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &vk_ctx->depth_image, &vk_ctx->depth_image_memory);

    vk_ctx->depth_image_view = create_image_view(vk_ctx->depth_image, depth_format, VK_IMAGE_ASPECT_DEPTH_BIT);
}

static void create_framebuffers() {
    uint32_t swapchain_image_count = 0;
    vkGetSwapchainImagesKHR(vk_ctx->device, vk_ctx->swapchain, &swapchain_image_count, NULL);

    vk_ctx->swapchain_framebuffers = (VkFramebuffer*)malloc(swapchain_image_count * sizeof(VkFramebuffer));

    for (uint32_t i = 0; i < swapchain_image_count; i++) {
        VkImageView attachments[] = {
            vk_ctx->swapchain_image_views[i],
            vk_ctx->depth_image_view
        };

        VkFramebufferCreateInfo framebuffer_info = {};
        framebuffer_info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebuffer_info.renderPass = vk_ctx->render_pass;
        framebuffer_info.attachmentCount = 2;
        framebuffer_info.pAttachments = attachments;
        framebuffer_info.width = vk_ctx->swapchain_extent.width;
        framebuffer_info.height = vk_ctx->swapchain_extent.height;
        framebuffer_info.layers = 1;

        if (vkCreateFramebuffer(vk_ctx->device, &framebuffer_info, NULL, &vk_ctx->swapchain_framebuffers[i]) != VK_SUCCESS) {
            fprintf(stderr, "Failed to create framebuffer\n");
            return;
        }
    }
}

typedef struct {
    char* data;
    size_t size;
} FileData;

static FileData read_file(const char* filename) {
    FileData result = {NULL, 0};
    fprintf(stderr, "Attempting to read file: %s\n", filename);
    FILE* file = fopen(filename, "rb");
    if (!file) {
        fprintf(stderr, "Failed to open file: %s\n", filename);
        return result;
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);

    char* buffer = (char*)malloc(size);
    if (!buffer) {
        fprintf(stderr, "Failed to allocate memory for file: %s\n", filename);
        fclose(file);
        return result;
    }

    size_t read_size = fread(buffer, 1, size, file);
    fclose(file);

    result.data = buffer;
    result.size = read_size;
    return result;
}

static FileData read_file_quiet(const char* filename) {
    FileData result = {NULL, 0};
    FILE* file = fopen(filename, "rb");
    if (!file) {
        return result;
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);

    char* buffer = (char*)malloc(size);
    if (!buffer) {
        fclose(file);
        return result;
    }

    size_t read_size = fread(buffer, 1, size, file);
    fclose(file);

    result.data = buffer;
    result.size = read_size;
    return result;
}

static VkShaderModule create_shader_module(const FileData* code) {
    VkShaderModuleCreateInfo create_info = {};
    create_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    create_info.codeSize = code->size;
    create_info.pCode = (const uint32_t*)code->data;

    VkShaderModule shader_module;
    if (vkCreateShaderModule(vk_ctx->device, &create_info, NULL, &shader_module) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create shader module\n");
        return VK_NULL_HANDLE;
    }

    return shader_module;
}

static void create_descriptor_set_layout() {
    // PBR material descriptor set layout with 3 combined image samplers + 1 UBO
    VkDescriptorSetLayoutBinding bindings[4];
    
    // Binding 0: Base color texture
    bindings[0].binding = 0;
    bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bindings[0].descriptorCount = 1;
    bindings[0].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    bindings[0].pImmutableSamplers = NULL;
    
    // Binding 1: Metallic-Roughness texture
    bindings[1].binding = 1;
    bindings[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bindings[1].descriptorCount = 1;
    bindings[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    bindings[1].pImmutableSamplers = NULL;
    
    // Binding 2: Normal texture
    bindings[2].binding = 2;
    bindings[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bindings[2].descriptorCount = 1;
    bindings[2].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    bindings[2].pImmutableSamplers = NULL;

    // Binding 3: Material parameters uniform buffer
    bindings[3].binding = 3;
    bindings[3].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    bindings[3].descriptorCount = 1;
    bindings[3].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    bindings[3].pImmutableSamplers = NULL;
    
    VkDescriptorSetLayoutCreateInfo layout_info = {};
    layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layout_info.bindingCount = 4;
    layout_info.pBindings = bindings;
    
    if (vkCreateDescriptorSetLayout(vk_ctx->device, &layout_info, NULL, &vk_ctx->material_descriptor_set_layout) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create descriptor set layout\n");
    }
    LOG_SYSTEM("Created material descriptor set layout\n");
}

static void create_lighting_descriptor_set_layout() {
    VkDescriptorSetLayoutBinding binding = {};
    binding.binding = 0;
    binding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    binding.descriptorCount = 1;
    binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    binding.pImmutableSamplers = NULL;

    VkDescriptorSetLayoutCreateInfo layout_info = {};
    layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layout_info.bindingCount = 1;
    layout_info.pBindings = &binding;

    if (vkCreateDescriptorSetLayout(vk_ctx->device, &layout_info, NULL, &vk_ctx->lighting_descriptor_set_layout) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create lighting descriptor set layout\n");
        return;
    }

    LOG_SYSTEM("Created lighting descriptor set layout\n");
}

static void create_ibl_descriptor_set_layout() {
    VkDescriptorSetLayoutBinding bindings[3];
    for (int i = 0; i < 3; i++) {
        bindings[i] = {};
        bindings[i].binding = (uint32_t)i;
        bindings[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        bindings[i].descriptorCount = 1;
        bindings[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        bindings[i].pImmutableSamplers = NULL;
    }

    VkDescriptorSetLayoutCreateInfo layout_info = {};
    layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layout_info.bindingCount = 3;
    layout_info.pBindings = bindings;

    if (vkCreateDescriptorSetLayout(vk_ctx->device, &layout_info, NULL, &vk_ctx->ibl_descriptor_set_layout) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create IBL descriptor set layout\n");
        return;
    }

    LOG_SYSTEM("Created IBL descriptor set layout\n");
}

static void create_descriptor_pool() {
    // Pool sizes for material textures (3 samplers + 1 UBO per material)
    VkDescriptorPoolSize pool_sizes[2];
    pool_sizes[0].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    pool_sizes[0].descriptorCount = (MAX_MATERIALS + 1) * 3;  // 3 textures per material (+ default)
    pool_sizes[1].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    pool_sizes[1].descriptorCount = (MAX_MATERIALS + 1) * 1;  // 1 UBO per material (+ default)
    
    VkDescriptorPoolCreateInfo pool_info = {};
    pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pool_info.poolSizeCount = 2;
    pool_info.pPoolSizes = pool_sizes;
    pool_info.maxSets = MAX_MATERIALS + 1;
    
    if (vkCreateDescriptorPool(vk_ctx->device, &pool_info, NULL, &vk_ctx->descriptor_pool) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create descriptor pool\n");
    }
    LOG_SYSTEM("Created descriptor pool for %d materials\n", MAX_MATERIALS);
}

static void create_lighting_descriptors() {
    VkDeviceSize buffer_size = sizeof(struct LightingUBOData);

    // Descriptor pool for per-frame lighting UBOs
    VkDescriptorPoolSize pool_size = {};
    pool_size.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    pool_size.descriptorCount = MAX_FRAMES_IN_FLIGHT;

    VkDescriptorPoolCreateInfo pool_info = {};
    pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pool_info.poolSizeCount = 1;
    pool_info.pPoolSizes = &pool_size;
    pool_info.maxSets = MAX_FRAMES_IN_FLIGHT;

    if (vkCreateDescriptorPool(vk_ctx->device, &pool_info, NULL, &vk_ctx->lighting_descriptor_pool) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create lighting descriptor pool\n");
        return;
    }

    // Allocate per-frame descriptor sets (set 1)
    VkDescriptorSetLayout layouts[MAX_FRAMES_IN_FLIGHT];
    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        layouts[i] = vk_ctx->lighting_descriptor_set_layout;
    }

    VkDescriptorSetAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    alloc_info.descriptorPool = vk_ctx->lighting_descriptor_pool;
    alloc_info.descriptorSetCount = MAX_FRAMES_IN_FLIGHT;
    alloc_info.pSetLayouts = layouts;

    if (vkAllocateDescriptorSets(vk_ctx->device, &alloc_info, vk_ctx->lighting_descriptor_sets) != VK_SUCCESS) {
        fprintf(stderr, "Failed to allocate lighting descriptor sets\n");
        return;
    }

    // Create per-frame uniform buffers and write descriptors
    for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        CreateBuffer(buffer_size, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                     VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                     &vk_ctx->lighting_uniform_buffers[i], &vk_ctx->lighting_uniform_memories[i]);

        if (vk_ctx->lighting_uniform_memories[i] == VK_NULL_HANDLE) {
            fprintf(stderr, "Failed to create lighting uniform buffer memory\n");
            return;
        }

        if (vkMapMemory(vk_ctx->device, vk_ctx->lighting_uniform_memories[i], 0, buffer_size, 0,
                        &vk_ctx->lighting_ubo_mapped[i]) != VK_SUCCESS) {
            fprintf(stderr, "Failed to map lighting uniform memory\n");
            vk_ctx->lighting_ubo_mapped[i] = NULL;
            return;
        }

        const struct LightingUBOData* init_data = GetLightingUBOData();
        if (init_data && vk_ctx->lighting_ubo_mapped[i]) {
            memcpy(vk_ctx->lighting_ubo_mapped[i], init_data, sizeof(struct LightingUBOData));
        }
        vk_ctx->lighting_ubo_uploaded_version[i] = GetLightingUBOVersion();

        VkDescriptorBufferInfo buffer_info = {};
        buffer_info.buffer = vk_ctx->lighting_uniform_buffers[i];
        buffer_info.offset = 0;
        buffer_info.range = buffer_size;

        VkWriteDescriptorSet write = {};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = vk_ctx->lighting_descriptor_sets[i];
        write.dstBinding = 0;
        write.dstArrayElement = 0;
        write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        write.descriptorCount = 1;
        write.pBufferInfo = &buffer_info;

        vkUpdateDescriptorSets(vk_ctx->device, 1, &write, 0, NULL);
    }

    LOG_SYSTEM("Created lighting UBO buffers and descriptors (%d frames)\n", MAX_FRAMES_IN_FLIGHT);
}

static void create_ibl_descriptor_pool() {
    VkDescriptorPoolSize pool_size = {};
    pool_size.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    pool_size.descriptorCount = 3;

    VkDescriptorPoolCreateInfo pool_info = {};
    pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pool_info.poolSizeCount = 1;
    pool_info.pPoolSizes = &pool_size;
    pool_info.maxSets = 1;

    if (vkCreateDescriptorPool(vk_ctx->device, &pool_info, NULL, &vk_ctx->ibl_descriptor_pool) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create IBL descriptor pool\n");
        return;
    }

    LOG_SYSTEM("Created IBL descriptor pool\n");
}

static void create_ibl_descriptor_set() {
    if (vk_ctx->ibl_descriptor_pool == VK_NULL_HANDLE) {
        fprintf(stderr, "IBL descriptor pool not initialized\n");
        return;
    }
    if (vk_ctx->ibl_descriptor_set_layout == VK_NULL_HANDLE) {
        fprintf(stderr, "IBL descriptor set layout not initialized\n");
        return;
    }
    if (vk_ctx->env_prefiltered_cubemap.view == VK_NULL_HANDLE ||
        vk_ctx->env_prefiltered_cubemap.sampler == VK_NULL_HANDLE ||
        vk_ctx->env_irradiance_cubemap.view == VK_NULL_HANDLE ||
        vk_ctx->env_irradiance_cubemap.sampler == VK_NULL_HANDLE ||
        vk_ctx->brdf_lut_texture.view == VK_NULL_HANDLE ||
        vk_ctx->brdf_lut_texture.sampler == VK_NULL_HANDLE) {
        fprintf(stderr, "IBL textures not initialized\n");
        return;
    }

    VkDescriptorSetAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    alloc_info.descriptorPool = vk_ctx->ibl_descriptor_pool;
    alloc_info.descriptorSetCount = 1;
    alloc_info.pSetLayouts = &vk_ctx->ibl_descriptor_set_layout;

    if (vkAllocateDescriptorSets(vk_ctx->device, &alloc_info, &vk_ctx->ibl_descriptor_set) != VK_SUCCESS) {
        fprintf(stderr, "Failed to allocate IBL descriptor set\n");
        return;
    }

    update_ibl_descriptor_set();
}

static void update_ibl_descriptor_set() {
    if (!vk_ctx) return;
    if (vk_ctx->ibl_descriptor_set == VK_NULL_HANDLE) return;
    if (vk_ctx->env_prefiltered_cubemap.view == VK_NULL_HANDLE ||
        vk_ctx->env_prefiltered_cubemap.sampler == VK_NULL_HANDLE ||
        vk_ctx->env_irradiance_cubemap.view == VK_NULL_HANDLE ||
        vk_ctx->env_irradiance_cubemap.sampler == VK_NULL_HANDLE ||
        vk_ctx->brdf_lut_texture.view == VK_NULL_HANDLE ||
        vk_ctx->brdf_lut_texture.sampler == VK_NULL_HANDLE) {
        fprintf(stderr, "IBL textures not initialized\n");
        return;
    }

    VkDescriptorImageInfo image_infos[3];
    image_infos[0] = {};
    image_infos[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    image_infos[0].imageView = vk_ctx->env_prefiltered_cubemap.view;
    image_infos[0].sampler = vk_ctx->env_prefiltered_cubemap.sampler;

    image_infos[1] = {};
    image_infos[1].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    image_infos[1].imageView = vk_ctx->env_irradiance_cubemap.view;
    image_infos[1].sampler = vk_ctx->env_irradiance_cubemap.sampler;

    image_infos[2] = {};
    image_infos[2].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    image_infos[2].imageView = vk_ctx->brdf_lut_texture.view;
    image_infos[2].sampler = vk_ctx->brdf_lut_texture.sampler;

    VkWriteDescriptorSet writes[3];
    for (int i = 0; i < 3; i++) {
        writes[i] = {};
        writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[i].dstSet = vk_ctx->ibl_descriptor_set;
        writes[i].dstBinding = (uint32_t)i;
        writes[i].dstArrayElement = 0;
        writes[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        writes[i].descriptorCount = 1;
        writes[i].pImageInfo = &image_infos[i];
    }

    vkUpdateDescriptorSets(vk_ctx->device, 3, writes, 0, NULL);

    LOG_SYSTEM("Updated IBL descriptor set\n");
}

static void create_solid_texture(struct Texture* texture, const unsigned char pixel[4],
                                 VkFormat format, const char* label) {
    if (!texture) return;

    VkDeviceSize image_size = 4;

    VkBuffer staging_buffer;
    VkDeviceMemory staging_memory;
    CreateBuffer(image_size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 &staging_buffer, &staging_memory);

    void* data;
    vkMapMemory(vk_ctx->device, staging_memory, 0, image_size, 0, &data);
    memcpy(data, pixel, image_size);
    vkUnmapMemory(vk_ctx->device, staging_memory);

    VkImageCreateInfo image_info = {};
    image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    image_info.imageType = VK_IMAGE_TYPE_2D;
    image_info.extent.width = 1;
    image_info.extent.height = 1;
    image_info.extent.depth = 1;
    image_info.mipLevels = 1;
    image_info.arrayLayers = 1;
    image_info.format = format;
    image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    image_info.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    image_info.samples = VK_SAMPLE_COUNT_1_BIT;
    image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    vkCreateImage(vk_ctx->device, &image_info, NULL, &texture->image);

    VkMemoryRequirements mem_requirements;
    vkGetImageMemoryRequirements(vk_ctx->device, texture->image, &mem_requirements);

    VkMemoryAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = mem_requirements.size;
    alloc_info.memoryTypeIndex = find_memory_type(mem_requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    vkAllocateMemory(vk_ctx->device, &alloc_info, NULL, &texture->memory);
    vkBindImageMemory(vk_ctx->device, texture->image, texture->memory, 0);

    VkCommandBuffer cmd;
    VkCommandBufferAllocateInfo cmd_alloc = {};
    cmd_alloc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cmd_alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmd_alloc.commandPool = vk_ctx->command_pool;
    cmd_alloc.commandBufferCount = 1;
    vkAllocateCommandBuffers(vk_ctx->device, &cmd_alloc, &cmd);

    VkCommandBufferBeginInfo begin_info = {};
    begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &begin_info);

    VkImageMemoryBarrier barrier = {};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = texture->image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = 1;
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         0, 0, NULL, 0, NULL, 1, &barrier);

    VkBufferImageCopy region = {};
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1;
    region.imageExtent = {1, 1, 1};
    vkCmdCopyBufferToImage(cmd, staging_buffer, texture->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                         0, 0, NULL, 0, NULL, 1, &barrier);

    vkEndCommandBuffer(cmd);

    VkSubmitInfo submit = {};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &cmd;
    vkQueueSubmit(vk_ctx->graphics_queue, 1, &submit, VK_NULL_HANDLE);
    vkQueueWaitIdle(vk_ctx->graphics_queue);
    vkFreeCommandBuffers(vk_ctx->device, vk_ctx->command_pool, 1, &cmd);

    vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
    vkFreeMemory(vk_ctx->device, staging_memory, NULL);

    VkImageViewCreateInfo view_info = {};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = texture->image;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view_info.format = format;
    view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    view_info.subresourceRange.baseMipLevel = 0;
    view_info.subresourceRange.levelCount = 1;
    view_info.subresourceRange.baseArrayLayer = 0;
    view_info.subresourceRange.layerCount = 1;
    vkCreateImageView(vk_ctx->device, &view_info, NULL, &texture->view);

    VkSamplerCreateInfo sampler_info = {};
    sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sampler_info.magFilter = VK_FILTER_NEAREST;
    sampler_info.minFilter = VK_FILTER_NEAREST;
    sampler_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    sampler_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    sampler_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    sampler_info.anisotropyEnable = VK_FALSE;
    sampler_info.borderColor = VK_BORDER_COLOR_INT_OPAQUE_WHITE;
    sampler_info.unnormalizedCoordinates = VK_FALSE;
    sampler_info.compareEnable = VK_FALSE;
    sampler_info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    vkCreateSampler(vk_ctx->device, &sampler_info, NULL, &texture->sampler);

    texture->width = 1;
    texture->height = 1;

    LOG_SYSTEM("Created %s\n", label);
}

static int create_texture_resource_from_pixels(struct Texture* texture, const unsigned char* pixels,
                                               uint32_t width, uint32_t height, uint32_t channels,
                                               VkFormat format, VkSamplerAddressMode address_mode) {
    if (!texture || !pixels || width == 0 || height == 0) return 0;

    VkDeviceSize image_size = (VkDeviceSize)width * (VkDeviceSize)height * 4;
    VkBuffer staging_buffer = VK_NULL_HANDLE;
    VkDeviceMemory staging_memory = VK_NULL_HANDLE;
    CreateBuffer(image_size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 &staging_buffer, &staging_memory);

    void* data = NULL;
    if (vkMapMemory(vk_ctx->device, staging_memory, 0, image_size, 0, &data) != VK_SUCCESS) {
        vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
        vkFreeMemory(vk_ctx->device, staging_memory, NULL);
        return 0;
    }

    if (channels == 4) {
        memcpy(data, pixels, image_size);
    } else {
        unsigned char* dst = (unsigned char*)data;
        for (uint32_t i = 0; i < width * height; i++) {
            const unsigned char* src = pixels + i * channels;
            dst[i * 4 + 0] = src[0];
            dst[i * 4 + 1] = (channels > 1) ? src[1] : src[0];
            dst[i * 4 + 2] = (channels > 2) ? src[2] : src[0];
            dst[i * 4 + 3] = (channels > 3) ? src[3] : 255;
        }
    }
    vkUnmapMemory(vk_ctx->device, staging_memory);

    VkImageCreateInfo image_info = {};
    image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    image_info.imageType = VK_IMAGE_TYPE_2D;
    image_info.extent.width = width;
    image_info.extent.height = height;
    image_info.extent.depth = 1;
    image_info.mipLevels = 1;
    image_info.arrayLayers = 1;
    image_info.format = format;
    image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    image_info.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    image_info.samples = VK_SAMPLE_COUNT_1_BIT;
    image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateImage(vk_ctx->device, &image_info, NULL, &texture->image) != VK_SUCCESS) {
        vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
        vkFreeMemory(vk_ctx->device, staging_memory, NULL);
        return 0;
    }

    VkMemoryRequirements mem_requirements;
    vkGetImageMemoryRequirements(vk_ctx->device, texture->image, &mem_requirements);

    VkMemoryAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = mem_requirements.size;
    alloc_info.memoryTypeIndex = find_memory_type(mem_requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    if (vkAllocateMemory(vk_ctx->device, &alloc_info, NULL, &texture->memory) != VK_SUCCESS) {
        vkDestroyImage(vk_ctx->device, texture->image, NULL);
        vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
        vkFreeMemory(vk_ctx->device, staging_memory, NULL);
        return 0;
    }

    vkBindImageMemory(vk_ctx->device, texture->image, texture->memory, 0);

    transition_image_layout(texture->image, format, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    copy_buffer_to_image(staging_buffer, texture->image, width, height);
    transition_image_layout(texture->image, format, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
    vkFreeMemory(vk_ctx->device, staging_memory, NULL);

    VkImageViewCreateInfo view_info = {};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = texture->image;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view_info.format = format;
    view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    view_info.subresourceRange.baseMipLevel = 0;
    view_info.subresourceRange.levelCount = 1;
    view_info.subresourceRange.baseArrayLayer = 0;
    view_info.subresourceRange.layerCount = 1;

    if (vkCreateImageView(vk_ctx->device, &view_info, NULL, &texture->view) != VK_SUCCESS) {
        destroy_texture_resource(texture);
        return 0;
    }

    VkSamplerCreateInfo sampler_info = {};
    sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sampler_info.magFilter = VK_FILTER_LINEAR;
    sampler_info.minFilter = VK_FILTER_LINEAR;
    sampler_info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    sampler_info.addressModeU = address_mode;
    sampler_info.addressModeV = address_mode;
    sampler_info.addressModeW = address_mode;
    sampler_info.anisotropyEnable = VK_FALSE;
    sampler_info.maxAnisotropy = 1.0f;
    sampler_info.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    sampler_info.unnormalizedCoordinates = VK_FALSE;
    sampler_info.compareEnable = VK_FALSE;
    sampler_info.minLod = 0.0f;
    sampler_info.maxLod = 0.0f;

    if (vkCreateSampler(vk_ctx->device, &sampler_info, NULL, &texture->sampler) != VK_SUCCESS) {
        destroy_texture_resource(texture);
        return 0;
    }

    texture->width = width;
    texture->height = height;
    return 1;
}

static void create_default_textures() {
    unsigned char white_pixel[4] = {255, 255, 255, 255};
    unsigned char normal_pixel[4] = {128, 128, 255, 255};

    create_solid_texture(&vk_ctx->default_white_texture, white_pixel,
                         VK_FORMAT_R8G8B8A8_SRGB, "default white texture");
    create_solid_texture(&vk_ctx->default_normal_texture, normal_pixel,
                         VK_FORMAT_R8G8B8A8_UNORM, "default normal texture");
}

#define DEFAULT_ENV_CUBEMAP_SIZE 64
#define DEFAULT_IRRADIANCE_CUBEMAP_SIZE 32

static uint32_t calc_mip_levels(uint32_t size) {
    uint32_t levels = 1;
    while (size > 1) {
        size >>= 1;
        levels++;
    }
    return levels;
}

static unsigned char float_to_u8(float value) {
    if (value < 0.0f) value = 0.0f;
    if (value > 1.0f) value = 1.0f;
    return (unsigned char)(value * 255.0f + 0.5f);
}

static void fill_cubemap_face(unsigned char* dst, uint32_t size, float r, float g, float b, float brightness) {
    unsigned char cr = float_to_u8(r * brightness);
    unsigned char cg = float_to_u8(g * brightness);
    unsigned char cb = float_to_u8(b * brightness);
    uint32_t pixel_count = size * size;
    for (uint32_t i = 0; i < pixel_count; i++) {
        dst[i * 4 + 0] = cr;
        dst[i * 4 + 1] = cg;
        dst[i * 4 + 2] = cb;
        dst[i * 4 + 3] = 255;
    }
}

static void transition_image_layout_full(VkImage image, VkImageLayout old_layout, VkImageLayout new_layout,
                                         uint32_t mip_levels, uint32_t layer_count) {
    VkCommandBuffer command_buffer;
    VkCommandBufferAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc_info.commandPool = vk_ctx->command_pool;
    alloc_info.commandBufferCount = 1;
    vkAllocateCommandBuffers(vk_ctx->device, &alloc_info, &command_buffer);

    VkCommandBufferBeginInfo begin_info = {};
    begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(command_buffer, &begin_info);

    VkImageMemoryBarrier barrier = {};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = old_layout;
    barrier.newLayout = new_layout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = mip_levels;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = layer_count;

    VkPipelineStageFlags source_stage;
    VkPipelineStageFlags destination_stage;

    if (old_layout == VK_IMAGE_LAYOUT_UNDEFINED && new_layout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
        barrier.srcAccessMask = 0;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        source_stage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
        destination_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    } else if (old_layout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && new_layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        source_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        destination_stage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    } else {
        fprintf(stderr, "Unsupported layout transition\n");
        vkEndCommandBuffer(command_buffer);
        vkFreeCommandBuffers(vk_ctx->device, vk_ctx->command_pool, 1, &command_buffer);
        return;
    }

    vkCmdPipelineBarrier(command_buffer, source_stage, destination_stage, 0, 0, NULL, 0, NULL, 1, &barrier);

    vkEndCommandBuffer(command_buffer);

    VkSubmitInfo submit_info = {};
    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit_info.commandBufferCount = 1;
    submit_info.pCommandBuffers = &command_buffer;
    vkQueueSubmit(vk_ctx->graphics_queue, 1, &submit_info, VK_NULL_HANDLE);
    vkQueueWaitIdle(vk_ctx->graphics_queue);

    vkFreeCommandBuffers(vk_ctx->device, vk_ctx->command_pool, 1, &command_buffer);
}

static void copy_buffer_to_image_regions(VkBuffer buffer, VkImage image,
                                         const VkBufferImageCopy* regions, uint32_t region_count) {
    VkCommandBuffer command_buffer;
    VkCommandBufferAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc_info.commandPool = vk_ctx->command_pool;
    alloc_info.commandBufferCount = 1;
    vkAllocateCommandBuffers(vk_ctx->device, &alloc_info, &command_buffer);

    VkCommandBufferBeginInfo begin_info = {};
    begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(command_buffer, &begin_info);

    vkCmdCopyBufferToImage(command_buffer, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                           region_count, regions);

    vkEndCommandBuffer(command_buffer);

    VkSubmitInfo submit_info = {};
    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit_info.commandBufferCount = 1;
    submit_info.pCommandBuffers = &command_buffer;
    vkQueueSubmit(vk_ctx->graphics_queue, 1, &submit_info, VK_NULL_HANDLE);
    vkQueueWaitIdle(vk_ctx->graphics_queue);

    vkFreeCommandBuffers(vk_ctx->device, vk_ctx->command_pool, 1, &command_buffer);
}

static void create_prefiltered_env_cubemap(struct CubemapTexture* cubemap, uint32_t size) {
    if (!cubemap || size == 0) return;

    uint32_t mip_levels = calc_mip_levels(size);
    size_t total_size = 0;
    for (uint32_t mip = 0; mip < mip_levels; mip++) {
        uint32_t mip_size = size >> mip;
        if (mip_size == 0) mip_size = 1;
        total_size += (size_t)mip_size * (size_t)mip_size * 4 * 6;
    }

    unsigned char* pixels = (unsigned char*)malloc(total_size);
    if (!pixels) {
        fprintf(stderr, "Failed to allocate prefiltered cubemap data\n");
        return;
    }

    uint32_t region_count = mip_levels * 6;
    VkBufferImageCopy* regions = (VkBufferImageCopy*)malloc(region_count * sizeof(VkBufferImageCopy));
    if (!regions) {
        fprintf(stderr, "Failed to allocate cubemap regions\n");
        free(pixels);
        return;
    }

    const float face_colors[6][3] = {
        {1.0f, 0.2f, 0.2f},  // +X
        {0.2f, 1.0f, 0.2f},  // -X
        {0.2f, 0.2f, 1.0f},  // +Y
        {1.0f, 1.0f, 0.2f},  // -Y
        {1.0f, 0.2f, 1.0f},  // +Z
        {0.2f, 1.0f, 1.0f}   // -Z
    };

    size_t offset = 0;
    uint32_t region_index = 0;
    for (uint32_t mip = 0; mip < mip_levels; mip++) {
        uint32_t mip_size = size >> mip;
        if (mip_size == 0) mip_size = 1;
        float mip_t = (mip_levels > 1) ? ((float)mip / (float)(mip_levels - 1)) : 0.0f;
        float brightness = 1.0f - 0.5f * mip_t;
        size_t face_size = (size_t)mip_size * (size_t)mip_size * 4;

        for (uint32_t face = 0; face < 6; face++) {
            fill_cubemap_face(pixels + offset, mip_size,
                              face_colors[face][0], face_colors[face][1], face_colors[face][2],
                              brightness);

            VkBufferImageCopy* region = &regions[region_index++];
            region->bufferOffset = offset;
            region->bufferRowLength = 0;
            region->bufferImageHeight = 0;
            region->imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            region->imageSubresource.mipLevel = mip;
            region->imageSubresource.baseArrayLayer = face;
            region->imageSubresource.layerCount = 1;
            region->imageOffset.x = 0;
            region->imageOffset.y = 0;
            region->imageOffset.z = 0;
            region->imageExtent.width = mip_size;
            region->imageExtent.height = mip_size;
            region->imageExtent.depth = 1;

            offset += face_size;
        }
    }

    VkBuffer staging_buffer;
    VkDeviceMemory staging_memory;
    CreateBuffer((VkDeviceSize)total_size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 &staging_buffer, &staging_memory);

    void* data = NULL;
    if (vkMapMemory(vk_ctx->device, staging_memory, 0, (VkDeviceSize)total_size, 0, &data) != VK_SUCCESS) {
        fprintf(stderr, "Failed to map prefiltered cubemap staging buffer\n");
        vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
        vkFreeMemory(vk_ctx->device, staging_memory, NULL);
        free(pixels);
        free(regions);
        return;
    }
    memcpy(data, pixels, total_size);
    vkUnmapMemory(vk_ctx->device, staging_memory);

    VkImageCreateInfo image_info = {};
    image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    image_info.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    image_info.imageType = VK_IMAGE_TYPE_2D;
    image_info.extent.width = size;
    image_info.extent.height = size;
    image_info.extent.depth = 1;
    image_info.mipLevels = mip_levels;
    image_info.arrayLayers = 6;
    image_info.format = VK_FORMAT_R8G8B8A8_UNORM;
    image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    image_info.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    image_info.samples = VK_SAMPLE_COUNT_1_BIT;
    image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateImage(vk_ctx->device, &image_info, NULL, &cubemap->image) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create prefiltered cubemap image\n");
        vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
        vkFreeMemory(vk_ctx->device, staging_memory, NULL);
        free(pixels);
        free(regions);
        return;
    }

    VkMemoryRequirements mem_requirements;
    vkGetImageMemoryRequirements(vk_ctx->device, cubemap->image, &mem_requirements);

    VkMemoryAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = mem_requirements.size;
    alloc_info.memoryTypeIndex = find_memory_type(mem_requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    if (vkAllocateMemory(vk_ctx->device, &alloc_info, NULL, &cubemap->memory) != VK_SUCCESS) {
        fprintf(stderr, "Failed to allocate prefiltered cubemap memory\n");
        vkDestroyImage(vk_ctx->device, cubemap->image, NULL);
        vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
        vkFreeMemory(vk_ctx->device, staging_memory, NULL);
        free(pixels);
        free(regions);
        return;
    }

    vkBindImageMemory(vk_ctx->device, cubemap->image, cubemap->memory, 0);

    transition_image_layout_full(cubemap->image, VK_IMAGE_LAYOUT_UNDEFINED,
                                 VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, mip_levels, 6);
    copy_buffer_to_image_regions(staging_buffer, cubemap->image, regions, region_count);
    transition_image_layout_full(cubemap->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                 VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, mip_levels, 6);

    vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
    vkFreeMemory(vk_ctx->device, staging_memory, NULL);
    free(pixels);
    free(regions);

    VkImageViewCreateInfo view_info = {};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = cubemap->image;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_CUBE;
    view_info.format = VK_FORMAT_R8G8B8A8_UNORM;
    view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    view_info.subresourceRange.baseMipLevel = 0;
    view_info.subresourceRange.levelCount = mip_levels;
    view_info.subresourceRange.baseArrayLayer = 0;
    view_info.subresourceRange.layerCount = 6;

    if (vkCreateImageView(vk_ctx->device, &view_info, NULL, &cubemap->view) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create prefiltered cubemap image view\n");
        destroy_cubemap(cubemap);
        return;
    }

    VkSamplerCreateInfo sampler_info = {};
    sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sampler_info.magFilter = VK_FILTER_LINEAR;
    sampler_info.minFilter = VK_FILTER_LINEAR;
    sampler_info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    sampler_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.anisotropyEnable = VK_FALSE;
    sampler_info.maxAnisotropy = 1.0f;
    sampler_info.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    sampler_info.unnormalizedCoordinates = VK_FALSE;
    sampler_info.compareEnable = VK_FALSE;
    sampler_info.minLod = 0.0f;
    sampler_info.maxLod = (float)(mip_levels - 1);

    if (vkCreateSampler(vk_ctx->device, &sampler_info, NULL, &cubemap->sampler) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create prefiltered cubemap sampler\n");
        destroy_cubemap(cubemap);
        return;
    }

    cubemap->size = size;
    cubemap->mip_levels = mip_levels;

    LOG_SYSTEM("Created prefiltered environment cubemap (%ux%u, %u mips)\n", size, size, mip_levels);
}

static void destroy_cubemap(struct CubemapTexture* cubemap) {
    if (!cubemap) return;
    if (cubemap->sampler != VK_NULL_HANDLE) {
        vkDestroySampler(vk_ctx->device, cubemap->sampler, NULL);
        cubemap->sampler = VK_NULL_HANDLE;
    }
    if (cubemap->view != VK_NULL_HANDLE) {
        vkDestroyImageView(vk_ctx->device, cubemap->view, NULL);
        cubemap->view = VK_NULL_HANDLE;
    }
    if (cubemap->image != VK_NULL_HANDLE) {
        vkDestroyImage(vk_ctx->device, cubemap->image, NULL);
        cubemap->image = VK_NULL_HANDLE;
    }
    if (cubemap->memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, cubemap->memory, NULL);
        cubemap->memory = VK_NULL_HANDLE;
    }
    cubemap->size = 0;
    cubemap->mip_levels = 0;
}

static void destroy_texture_resource(struct Texture* texture) {
    if (!texture) return;
    if (texture->sampler != VK_NULL_HANDLE) {
        vkDestroySampler(vk_ctx->device, texture->sampler, NULL);
        texture->sampler = VK_NULL_HANDLE;
    }
    if (texture->view != VK_NULL_HANDLE) {
        vkDestroyImageView(vk_ctx->device, texture->view, NULL);
        texture->view = VK_NULL_HANDLE;
    }
    if (texture->image != VK_NULL_HANDLE) {
        vkDestroyImage(vk_ctx->device, texture->image, NULL);
        texture->image = VK_NULL_HANDLE;
    }
    if (texture->memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, texture->memory, NULL);
        texture->memory = VK_NULL_HANDLE;
    }
    texture->width = 0;
    texture->height = 0;
}

static void create_default_ibl_resources() {
    unsigned char brdf_pixel[4] = {255, 255, 255, 255};

    create_prefiltered_env_cubemap(&vk_ctx->env_prefiltered_cubemap, DEFAULT_ENV_CUBEMAP_SIZE);
    create_prefiltered_env_cubemap(&vk_ctx->env_irradiance_cubemap, DEFAULT_IRRADIANCE_CUBEMAP_SIZE);
    create_solid_texture(&vk_ctx->brdf_lut_texture, brdf_pixel,
                         VK_FORMAT_R8G8B8A8_UNORM, "default BRDF LUT texture");
}

static int file_exists(const char* path) {
    FILE* file = fopen(path, "rb");
    if (!file) return 0;
    fclose(file);
    return 1;
}

static int build_env_path(char* out, size_t out_size, const char* dir_path, const char* filename) {
    if (!out || !dir_path || !filename || out_size == 0) return 0;
    size_t len = strlen(dir_path);
    const char* slash = (len > 0 && (dir_path[len - 1] == '/' || dir_path[len - 1] == '\\')) ? "" : "/";
    int written = snprintf(out, out_size, "%s%s%s", dir_path, slash, filename);
    return (written > 0 && (size_t)written < out_size);
}

static int select_env_file(char* out, size_t out_size, const char* dir_path, const char* base_name) {
    if (!out || !dir_path || !base_name) return 0;
    char filename[128];

    int written = snprintf(filename, sizeof(filename), "%s.ktx2", base_name);
    if (written > 0 && (size_t)written < sizeof(filename)) {
        if (build_env_path(out, out_size, dir_path, filename) && file_exists(out)) {
            return 1;
        }
    }

    written = snprintf(filename, sizeof(filename), "%s.ktx", base_name);
    if (written > 0 && (size_t)written < sizeof(filename)) {
        if (build_env_path(out, out_size, dir_path, filename) && file_exists(out)) {
            return 1;
        }
    }

    written = snprintf(filename, sizeof(filename), "%s.png", base_name);
    if (written > 0 && (size_t)written < sizeof(filename)) {
        if (build_env_path(out, out_size, dir_path, filename) && file_exists(out)) {
            return 1;
        }
    }

    return 0;
}

#ifdef RAMI_HAS_KTX
static int create_ktx_cubemap_view_and_sampler(const ktxVulkanTexture* vk_tex, struct CubemapTexture* out) {
    if (!vk_tex || !out) return 0;

    VkImageView view = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;

    VkImageViewCreateInfo view_info = {};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = vk_tex->image;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_CUBE;
    view_info.format = vk_tex->imageFormat;
    view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    view_info.subresourceRange.baseMipLevel = 0;
    view_info.subresourceRange.levelCount = vk_tex->levelCount;
    view_info.subresourceRange.baseArrayLayer = 0;
    view_info.subresourceRange.layerCount = 6;

    if (vkCreateImageView(vk_ctx->device, &view_info, NULL, &view) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create KTX cubemap view\n");
        return 0;
    }

    VkSamplerCreateInfo sampler_info = {};
    sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sampler_info.magFilter = VK_FILTER_LINEAR;
    sampler_info.minFilter = VK_FILTER_LINEAR;
    sampler_info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    sampler_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.anisotropyEnable = VK_FALSE;
    sampler_info.maxAnisotropy = 1.0f;
    sampler_info.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    sampler_info.unnormalizedCoordinates = VK_FALSE;
    sampler_info.compareEnable = VK_FALSE;
    sampler_info.minLod = 0.0f;
    sampler_info.maxLod = (vk_tex->levelCount > 0) ? (float)(vk_tex->levelCount - 1) : 0.0f;

    if (vkCreateSampler(vk_ctx->device, &sampler_info, NULL, &sampler) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create KTX cubemap sampler\n");
        vkDestroyImageView(vk_ctx->device, view, NULL);
        return 0;
    }

    out->image = vk_tex->image;
    out->memory = vk_tex->deviceMemory;
    out->view = view;
    out->sampler = sampler;
    out->size = vk_tex->width;
    out->mip_levels = vk_tex->levelCount;

    return 1;
}

static int create_ktx_texture2d_view_and_sampler(const ktxVulkanTexture* vk_tex, struct Texture* out) {
    if (!vk_tex || !out) return 0;

    VkImageView view = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;

    VkImageViewCreateInfo view_info = {};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = vk_tex->image;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view_info.format = vk_tex->imageFormat;
    view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    view_info.subresourceRange.baseMipLevel = 0;
    view_info.subresourceRange.levelCount = vk_tex->levelCount;
    view_info.subresourceRange.baseArrayLayer = 0;
    view_info.subresourceRange.layerCount = vk_tex->layerCount;

    if (vkCreateImageView(vk_ctx->device, &view_info, NULL, &view) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create KTX texture view\n");
        return 0;
    }

    VkSamplerCreateInfo sampler_info = {};
    sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sampler_info.magFilter = VK_FILTER_LINEAR;
    sampler_info.minFilter = VK_FILTER_LINEAR;
    sampler_info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    sampler_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.anisotropyEnable = VK_FALSE;
    sampler_info.maxAnisotropy = 1.0f;
    sampler_info.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    sampler_info.unnormalizedCoordinates = VK_FALSE;
    sampler_info.compareEnable = VK_FALSE;
    sampler_info.minLod = 0.0f;
    sampler_info.maxLod = (vk_tex->levelCount > 0) ? (float)(vk_tex->levelCount - 1) : 0.0f;

    if (vkCreateSampler(vk_ctx->device, &sampler_info, NULL, &sampler) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create KTX texture sampler\n");
        vkDestroyImageView(vk_ctx->device, view, NULL);
        return 0;
    }

    out->image = vk_tex->image;
    out->memory = vk_tex->deviceMemory;
    out->view = view;
    out->sampler = sampler;
    out->width = vk_tex->width;
    out->height = vk_tex->height;

    return 1;
}

static int load_ktx2_cubemap(const char* path, struct CubemapTexture* out) {
    if (!path || !out) return 0;

    ktxTexture* ktx = NULL;
    KTX_error_code rc = ktxTexture_CreateFromNamedFile(path, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &ktx);
    if (rc != KTX_SUCCESS || !ktx) {
        fprintf(stderr, "KTX load failed: %s\n", path);
        return 0;
    }

    if (!ktx->isCubemap || ktx->numFaces != 6 || ktx->numLayers != 1) {
        fprintf(stderr, "KTX cubemap expected: %s\n", path);
        ktxTexture_Destroy(ktx);
        return 0;
    }

    ktxVulkanDeviceInfo device_info;
    rc = ktxVulkanDeviceInfo_Construct(&device_info, vk_ctx->physical_device, vk_ctx->device,
                                       vk_ctx->graphics_queue, vk_ctx->command_pool, NULL);
    if (rc != KTX_SUCCESS) {
        fprintf(stderr, "KTX Vulkan init failed: %s\n", path);
        ktxTexture_Destroy(ktx);
        return 0;
    }

    ktxVulkanTexture vk_tex;
    rc = ktxTexture_VkUploadEx(ktx, &device_info, &vk_tex,
                               VK_IMAGE_TILING_OPTIMAL,
                               VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    if (rc != KTX_SUCCESS) {
        fprintf(stderr, "KTX Vulkan upload failed: %s\n", path);
        ktxVulkanDeviceInfo_Destruct(&device_info);
        ktxTexture_Destroy(ktx);
        return 0;
    }

    if (!create_ktx_cubemap_view_and_sampler(&vk_tex, out)) {
        ktxVulkanTexture_Destruct(&vk_tex, vk_ctx->device, NULL);
        ktxVulkanDeviceInfo_Destruct(&device_info);
        ktxTexture_Destroy(ktx);
        return 0;
    }

    ktxVulkanDeviceInfo_Destruct(&device_info);
    ktxTexture_Destroy(ktx);
    return 1;
}

static int load_ktx2_texture2d(const char* path, struct Texture* out) {
    if (!path || !out) return 0;

    ktxTexture* ktx = NULL;
    KTX_error_code rc = ktxTexture_CreateFromNamedFile(path, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &ktx);
    if (rc != KTX_SUCCESS || !ktx) {
        fprintf(stderr, "KTX load failed: %s\n", path);
        return 0;
    }

    if (ktx->isCubemap || ktx->numFaces != 1 || ktx->numLayers != 1) {
        fprintf(stderr, "KTX 2D texture expected: %s\n", path);
        ktxTexture_Destroy(ktx);
        return 0;
    }

    ktxVulkanDeviceInfo device_info;
    rc = ktxVulkanDeviceInfo_Construct(&device_info, vk_ctx->physical_device, vk_ctx->device,
                                       vk_ctx->graphics_queue, vk_ctx->command_pool, NULL);
    if (rc != KTX_SUCCESS) {
        fprintf(stderr, "KTX Vulkan init failed: %s\n", path);
        ktxTexture_Destroy(ktx);
        return 0;
    }

    ktxVulkanTexture vk_tex;
    rc = ktxTexture_VkUploadEx(ktx, &device_info, &vk_tex,
                               VK_IMAGE_TILING_OPTIMAL,
                               VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    if (rc != KTX_SUCCESS) {
        fprintf(stderr, "KTX Vulkan upload failed: %s\n", path);
        ktxVulkanDeviceInfo_Destruct(&device_info);
        ktxTexture_Destroy(ktx);
        return 0;
    }

    if (!create_ktx_texture2d_view_and_sampler(&vk_tex, out)) {
        ktxVulkanTexture_Destruct(&vk_tex, vk_ctx->device, NULL);
        ktxVulkanDeviceInfo_Destruct(&device_info);
        ktxTexture_Destroy(ktx);
        return 0;
    }

    ktxVulkanDeviceInfo_Destruct(&device_info);
    ktxTexture_Destroy(ktx);
    return 1;
}
#endif

static int load_brdf_lut_image(const char* path, struct Texture* out) {
    if (!path || !out) return 0;

    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* pixels = stbi_load(path, &width, &height, &channels, 4);
    if (!pixels) {
        fprintf(stderr, "Failed to load BRDF LUT image: %s\n", path);
        return 0;
    }

    int ok = create_texture_resource_from_pixels(out, pixels, (uint32_t)width, (uint32_t)height, 4,
                                                 VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    stbi_image_free(pixels);
    if (!ok) {
        fprintf(stderr, "Failed to create BRDF LUT texture from %s\n", path);
        return 0;
    }

    return 1;
}

static int load_ibl_from_ktx2(const char* dir_path,
                              struct CubemapTexture* prefiltered,
                              struct CubemapTexture* irradiance,
                              struct Texture* brdf_lut) {
#ifdef RAMI_HAS_KTX
    if (!dir_path || !prefiltered || !irradiance || !brdf_lut) return 0;

    char prefiltered_path[512];
    char irradiance_path[512];
    char brdf_path[512];

    if (!select_env_file(prefiltered_path, sizeof(prefiltered_path), dir_path, "prefiltered") ||
        !select_env_file(irradiance_path, sizeof(irradiance_path), dir_path, "irradiance") ||
        !select_env_file(brdf_path, sizeof(brdf_path), dir_path, "brdf_lut")) {
        fprintf(stderr, "Missing IBL files in %s\n", dir_path);
        return 0;
    }

    if (!load_ktx2_cubemap(prefiltered_path, prefiltered)) {
        return 0;
    }
    if (!load_ktx2_cubemap(irradiance_path, irradiance)) {
        destroy_cubemap(prefiltered);
        return 0;
    }
    if (!load_ktx2_texture2d(brdf_path, brdf_lut)) {
        fprintf(stderr, "KTX BRDF LUT load failed, trying image decode: %s\n", brdf_path);
        if (!load_brdf_lut_image(brdf_path, brdf_lut)) {
            destroy_cubemap(prefiltered);
            destroy_cubemap(irradiance);
            return 0;
        }
    }

    LOG_SYSTEM("Loaded IBL KTX2 assets from %s\n", dir_path);
    return 1;
#else
    (void)dir_path;
    (void)prefiltered;
    (void)irradiance;
    (void)brdf_lut;
    return 0;
#endif
}

static int build_prefilter_path(char* out, size_t out_size, const char* dir_path,
                                int mip, int face, const char* ext) {
    if (!out || !dir_path || !ext || out_size == 0) return 0;
    size_t len = strlen(dir_path);
    const char* slash = (len > 0 && (dir_path[len - 1] == '/' || dir_path[len - 1] == '\\')) ? "" : "/";
    int written = snprintf(out, out_size, "%s%sprefilter_mip%d_face%d.%s",
                           dir_path, slash, mip, face, ext);
    return (written > 0 && (size_t)written < out_size);
}

static int detect_prefilter_extension(const char* dir_path, char* out_ext, size_t out_ext_size, int* out_hdr) {
    if (!dir_path || !out_ext || !out_hdr) return 0;
    char path[512];
    const char* exts[] = {"hdr", "png", "jpg"};
    int hdr_flags[] = {1, 0, 0};
    for (int i = 0; i < 3; i++) {
        if (!build_prefilter_path(path, sizeof(path), dir_path, 0, 0, exts[i])) {
            continue;
        }
        if (file_exists(path)) {
            strncpy(out_ext, exts[i], out_ext_size);
            out_ext[out_ext_size - 1] = '\0';
            *out_hdr = hdr_flags[i];
            return 1;
        }
    }
    return 0;
}

static int load_prefiltered_env_from_directory(const char* dir_path, struct CubemapTexture* out) {
    if (!dir_path || !out) return 0;

    char ext[8];
    int is_hdr = 0;
    if (!detect_prefilter_extension(dir_path, ext, sizeof(ext), &is_hdr)) {
        fprintf(stderr, "No prefiltered cubemap found in %s\n", dir_path);
        return 0;
    }

    char path[512];
    if (!build_prefilter_path(path, sizeof(path), dir_path, 0, 0, ext)) {
        fprintf(stderr, "Failed to build prefilter path\n");
        return 0;
    }

    int width = 0;
    int height = 0;
    int channels = 0;
    if (is_hdr) {
        float* data = stbi_loadf(path, &width, &height, &channels, 4);
        if (!data) {
            fprintf(stderr, "Failed to load HDR prefilter face: %s\n", path);
            return 0;
        }
        stbi_image_free(data);
    } else {
        unsigned char* data = stbi_load(path, &width, &height, &channels, 4);
        if (!data) {
            fprintf(stderr, "Failed to load prefilter face: %s\n", path);
            return 0;
        }
        stbi_image_free(data);
    }
    (void)channels;

    if (width <= 0 || height <= 0 || width != height) {
        fprintf(stderr, "Prefiltered face must be square: %s\n", path);
        return 0;
    }

    uint32_t base_size = (uint32_t)width;
    uint32_t mip_levels = 0;
    while (mip_levels < 16) {
        if (!build_prefilter_path(path, sizeof(path), dir_path, (int)mip_levels, 0, ext)) break;
        if (!file_exists(path)) break;
        mip_levels++;
    }
    if (mip_levels == 0) {
        fprintf(stderr, "No mip levels found in %s\n", dir_path);
        return 0;
    }

    size_t bytes_per_pixel = is_hdr ? sizeof(float) * 4 : 4;
    size_t total_size = 0;
    for (uint32_t mip = 0; mip < mip_levels; mip++) {
        uint32_t mip_size = base_size >> mip;
        if (mip_size == 0) mip_size = 1;
        total_size += (size_t)mip_size * (size_t)mip_size * bytes_per_pixel * 6;
    }

    unsigned char* pixels = (unsigned char*)malloc(total_size);
    if (!pixels) {
        fprintf(stderr, "Failed to allocate prefiltered cubemap data\n");
        return 0;
    }

    uint32_t region_count = mip_levels * 6;
    VkBufferImageCopy* regions = (VkBufferImageCopy*)malloc(region_count * sizeof(VkBufferImageCopy));
    if (!regions) {
        fprintf(stderr, "Failed to allocate prefiltered cubemap regions\n");
        free(pixels);
        return 0;
    }

    size_t offset = 0;
    uint32_t region_index = 0;
    for (uint32_t mip = 0; mip < mip_levels; mip++) {
        uint32_t mip_size = base_size >> mip;
        if (mip_size == 0) mip_size = 1;
        size_t face_size = (size_t)mip_size * (size_t)mip_size * bytes_per_pixel;

        for (uint32_t face = 0; face < 6; face++) {
            if (!build_prefilter_path(path, sizeof(path), dir_path, (int)mip, (int)face, ext)) {
                fprintf(stderr, "Failed to build prefilter path\n");
                free(pixels);
                free(regions);
                return 0;
            }

            int face_w = 0;
            int face_h = 0;
            int face_c = 0;
            if (is_hdr) {
                float* data = stbi_loadf(path, &face_w, &face_h, &face_c, 4);
                if (!data) {
                    fprintf(stderr, "Failed to load HDR face: %s\n", path);
                    free(pixels);
                    free(regions);
                    return 0;
                }
                if (face_w != (int)mip_size || face_h != (int)mip_size) {
                    fprintf(stderr, "Unexpected HDR face size in %s\n", path);
                    stbi_image_free(data);
                    free(pixels);
                    free(regions);
                    return 0;
                }
                memcpy(pixels + offset, data, face_size);
                stbi_image_free(data);
            } else {
                unsigned char* data = stbi_load(path, &face_w, &face_h, &face_c, 4);
                if (!data) {
                    fprintf(stderr, "Failed to load face: %s\n", path);
                    free(pixels);
                    free(regions);
                    return 0;
                }
                if (face_w != (int)mip_size || face_h != (int)mip_size) {
                    fprintf(stderr, "Unexpected face size in %s\n", path);
                    stbi_image_free(data);
                    free(pixels);
                    free(regions);
                    return 0;
                }
                memcpy(pixels + offset, data, face_size);
                stbi_image_free(data);
            }
            (void)face_c;

            VkBufferImageCopy* region = &regions[region_index++];
            region->bufferOffset = offset;
            region->bufferRowLength = 0;
            region->bufferImageHeight = 0;
            region->imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            region->imageSubresource.mipLevel = mip;
            region->imageSubresource.baseArrayLayer = face;
            region->imageSubresource.layerCount = 1;
            region->imageOffset.x = 0;
            region->imageOffset.y = 0;
            region->imageOffset.z = 0;
            region->imageExtent.width = mip_size;
            region->imageExtent.height = mip_size;
            region->imageExtent.depth = 1;

            offset += face_size;
        }
    }

    VkBuffer staging_buffer;
    VkDeviceMemory staging_memory;
    CreateBuffer((VkDeviceSize)total_size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 &staging_buffer, &staging_memory);

    void* data = NULL;
    if (vkMapMemory(vk_ctx->device, staging_memory, 0, (VkDeviceSize)total_size, 0, &data) != VK_SUCCESS) {
        fprintf(stderr, "Failed to map prefiltered cubemap staging buffer\n");
        vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
        vkFreeMemory(vk_ctx->device, staging_memory, NULL);
        free(pixels);
        free(regions);
        return 0;
    }
    memcpy(data, pixels, total_size);
    vkUnmapMemory(vk_ctx->device, staging_memory);

    VkFormat format = is_hdr ? VK_FORMAT_R32G32B32A32_SFLOAT : VK_FORMAT_R8G8B8A8_UNORM;

    VkImageCreateInfo image_info = {};
    image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    image_info.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    image_info.imageType = VK_IMAGE_TYPE_2D;
    image_info.extent.width = base_size;
    image_info.extent.height = base_size;
    image_info.extent.depth = 1;
    image_info.mipLevels = mip_levels;
    image_info.arrayLayers = 6;
    image_info.format = format;
    image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    image_info.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    image_info.samples = VK_SAMPLE_COUNT_1_BIT;
    image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateImage(vk_ctx->device, &image_info, NULL, &out->image) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create prefiltered cubemap image\n");
        vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
        vkFreeMemory(vk_ctx->device, staging_memory, NULL);
        free(pixels);
        free(regions);
        return 0;
    }

    VkMemoryRequirements mem_requirements;
    vkGetImageMemoryRequirements(vk_ctx->device, out->image, &mem_requirements);

    VkMemoryAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = mem_requirements.size;
    alloc_info.memoryTypeIndex = find_memory_type(mem_requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    if (vkAllocateMemory(vk_ctx->device, &alloc_info, NULL, &out->memory) != VK_SUCCESS) {
        fprintf(stderr, "Failed to allocate prefiltered cubemap memory\n");
        vkDestroyImage(vk_ctx->device, out->image, NULL);
        vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
        vkFreeMemory(vk_ctx->device, staging_memory, NULL);
        free(pixels);
        free(regions);
        return 0;
    }

    vkBindImageMemory(vk_ctx->device, out->image, out->memory, 0);

    transition_image_layout_full(out->image, VK_IMAGE_LAYOUT_UNDEFINED,
                                 VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, mip_levels, 6);
    copy_buffer_to_image_regions(staging_buffer, out->image, regions, region_count);
    transition_image_layout_full(out->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                 VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, mip_levels, 6);

    vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
    vkFreeMemory(vk_ctx->device, staging_memory, NULL);
    free(pixels);
    free(regions);

    VkImageViewCreateInfo view_info = {};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = out->image;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_CUBE;
    view_info.format = format;
    view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    view_info.subresourceRange.baseMipLevel = 0;
    view_info.subresourceRange.levelCount = mip_levels;
    view_info.subresourceRange.baseArrayLayer = 0;
    view_info.subresourceRange.layerCount = 6;

    if (vkCreateImageView(vk_ctx->device, &view_info, NULL, &out->view) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create prefiltered cubemap image view\n");
        destroy_cubemap(out);
        return 0;
    }

    VkSamplerCreateInfo sampler_info = {};
    sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sampler_info.magFilter = VK_FILTER_LINEAR;
    sampler_info.minFilter = VK_FILTER_LINEAR;
    sampler_info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    sampler_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.anisotropyEnable = VK_FALSE;
    sampler_info.maxAnisotropy = 1.0f;
    sampler_info.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    sampler_info.unnormalizedCoordinates = VK_FALSE;
    sampler_info.compareEnable = VK_FALSE;
    sampler_info.minLod = 0.0f;
    sampler_info.maxLod = (float)(mip_levels - 1);

    if (vkCreateSampler(vk_ctx->device, &sampler_info, NULL, &out->sampler) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create prefiltered cubemap sampler\n");
        destroy_cubemap(out);
        return 0;
    }

    out->size = base_size;
    out->mip_levels = mip_levels;

    LOG_SYSTEM("Loaded prefiltered cubemap from %s (%ux%u, %u mips)\n",
               dir_path, base_size, base_size, mip_levels);

    return 1;
}

static void create_default_descriptor_set() {
    // Allocate default descriptor set
    VkDescriptorSetAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    alloc_info.descriptorPool = vk_ctx->descriptor_pool;
    alloc_info.descriptorSetCount = 1;
    alloc_info.pSetLayouts = &vk_ctx->material_descriptor_set_layout;

    if (vkAllocateDescriptorSets(vk_ctx->device, &alloc_info, &vk_ctx->default_descriptor_set) != VK_SUCCESS) {
        fprintf(stderr, "Failed to allocate default descriptor set\n");
        return;
    }

    // Default material UBO (2 vec4s)
    if (vk_ctx->default_material_uniform_buffer == VK_NULL_HANDLE) {
        VkDeviceSize ubo_size = 32;
        CreateBuffer(ubo_size, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                     VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                     &vk_ctx->default_material_uniform_buffer, &vk_ctx->default_material_uniform_memory);

        void* mapped = NULL;
        if (vkMapMemory(vk_ctx->device, vk_ctx->default_material_uniform_memory, 0, ubo_size, 0, &mapped) == VK_SUCCESS) {
            float params[8] = {
                1.0f, 1.0f, 1.0f, 1.0f,  // baseColorFactor
                0.0f, 0.5f, 0.5f, 0.0f   // metallicFactor, roughnessFactor, alphaCutoff, alphaMode(opaque)
            };
            memcpy(mapped, params, sizeof(params));
            vkUnmapMemory(vk_ctx->device, vk_ctx->default_material_uniform_memory);
        }
    }

    // Bind base/mr to default white, normal to default flat normal
    VkDescriptorImageInfo image_infos[3];
    image_infos[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    image_infos[0].imageView = vk_ctx->default_white_texture.view;
    image_infos[0].sampler = vk_ctx->default_white_texture.sampler;

    image_infos[1].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    image_infos[1].imageView = vk_ctx->default_white_texture.view;
    image_infos[1].sampler = vk_ctx->default_white_texture.sampler;

    image_infos[2].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    image_infos[2].imageView = vk_ctx->default_normal_texture.view;
    image_infos[2].sampler = vk_ctx->default_normal_texture.sampler;

    VkDescriptorBufferInfo buffer_info = {};
    buffer_info.buffer = vk_ctx->default_material_uniform_buffer;
    buffer_info.offset = 0;
    buffer_info.range = 32;

    VkWriteDescriptorSet descriptor_writes[4];
    for (int i = 0; i < 3; i++) {
        descriptor_writes[i] = {};
        descriptor_writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptor_writes[i].dstSet = vk_ctx->default_descriptor_set;
        descriptor_writes[i].dstBinding = i;
        descriptor_writes[i].dstArrayElement = 0;
        descriptor_writes[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        descriptor_writes[i].descriptorCount = 1;
        descriptor_writes[i].pImageInfo = &image_infos[i];
    }

    descriptor_writes[3] = {};
    descriptor_writes[3].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    descriptor_writes[3].dstSet = vk_ctx->default_descriptor_set;
    descriptor_writes[3].dstBinding = 3;
    descriptor_writes[3].dstArrayElement = 0;
    descriptor_writes[3].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    descriptor_writes[3].descriptorCount = 1;
    descriptor_writes[3].pBufferInfo = &buffer_info;

    vkUpdateDescriptorSets(vk_ctx->device, 4, descriptor_writes, 0, NULL);

    LOG_SYSTEM("Created default descriptor set\n");
}

static void create_instance_buffer() {
    vk_ctx->instance_capacity = MAX_INSTANCES;
    vk_ctx->instance_count = 0;
    
    VkDeviceSize buffer_size = sizeof(struct InstanceData) * MAX_INSTANCES;
    
    // Create staging buffer (host visible, for CPU updates)
    CreateBuffer(buffer_size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 &vk_ctx->instance_staging_buffer, &vk_ctx->instance_staging_memory);
    
    // Map staging buffer persistently
    vkMapMemory(vk_ctx->device, vk_ctx->instance_staging_memory, 0, buffer_size, 0, 
                (void**)&vk_ctx->instance_data_mapped);
    
    // Create device-local instance buffer
    CreateBuffer(buffer_size, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                 &vk_ctx->instance_buffer, &vk_ctx->instance_buffer_memory);
    
    LOG_SYSTEM("Created instance buffer for %u instances\n", MAX_INSTANCES);
}

static void create_graphics_pipeline() {
    FileData vert_shader_code = read_file_quiet("shaders/vert.spv");
    if (!vert_shader_code.data) {
        vert_shader_code = read_file("../shaders/vert.spv");
    }
    
    FileData frag_shader_code = read_file_quiet("shaders/frag.spv");
    if (!frag_shader_code.data) {
        frag_shader_code = read_file("../shaders/frag.spv");
    }
    
    if (!vert_shader_code.data || !frag_shader_code.data) {
        fprintf(stderr, "Failed to read shader files\n");
        return;
    }

    VkShaderModule vert_shader_module = create_shader_module(&vert_shader_code);
    VkShaderModule frag_shader_module = create_shader_module(&frag_shader_code);

    if (vert_shader_module == VK_NULL_HANDLE || frag_shader_module == VK_NULL_HANDLE) {
        fprintf(stderr, "Failed to create shader modules\n");
        free(vert_shader_code.data);
        free(frag_shader_code.data);
        return;
    }

    VkPipelineShaderStageCreateInfo vert_shader_stage_info = {};
    vert_shader_stage_info.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vert_shader_stage_info.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vert_shader_stage_info.module = vert_shader_module;
    vert_shader_stage_info.pName = "main";

    VkPipelineShaderStageCreateInfo frag_shader_stage_info = {};
    frag_shader_stage_info.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    frag_shader_stage_info.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    frag_shader_stage_info.module = frag_shader_module;
    frag_shader_stage_info.pName = "main";

    VkPipelineShaderStageCreateInfo shader_stages[] = {vert_shader_stage_info, frag_shader_stage_info};

    // Vertex input binding (describes how to read vertex data)
    // Vertex input bindings (binding 0: vertex, binding 1: instance)
    VkVertexInputBindingDescription bindings[2];
    // Per-vertex data
    bindings[0].binding = 0;
    bindings[0].stride = sizeof(struct Vertex);
    bindings[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    // Per-instance data
    bindings[1].binding = 1;
    bindings[1].stride = sizeof(struct InstanceData);
    bindings[1].inputRate = VK_VERTEX_INPUT_RATE_INSTANCE;

    // Vertex attributes (position, normal, uv, tangent, color + instance model matrix + instance color)
    // Binding 0 (per-vertex): locations 0-4
    // Binding 1 (per-instance): locations 5-9 (mat4 as 4 vec4s + color vec4)
    VkVertexInputAttributeDescription attributes[10];
    // Position (location 0)
    attributes[0].binding = 0;
    attributes[0].location = 0;
    attributes[0].format = VK_FORMAT_R32G32B32_SFLOAT;
    attributes[0].offset = offsetof(struct Vertex, position);
    // Normal (location 1)
    attributes[1].binding = 0;
    attributes[1].location = 1;
    attributes[1].format = VK_FORMAT_R32G32B32_SFLOAT;
    attributes[1].offset = offsetof(struct Vertex, normal);
    // UV (location 2)
    attributes[2].binding = 0;
    attributes[2].location = 2;
    attributes[2].format = VK_FORMAT_R32G32_SFLOAT;
    attributes[2].offset = offsetof(struct Vertex, uv);
    // Tangent (location 3)
    attributes[3].binding = 0;
    attributes[3].location = 3;
    attributes[3].format = VK_FORMAT_R32G32B32A32_SFLOAT;
    attributes[3].offset = offsetof(struct Vertex, tangent);
    // Vertex Color (location 4)
    attributes[4].binding = 0;
    attributes[4].location = 4;
    attributes[4].format = VK_FORMAT_R32G32B32_SFLOAT;
    attributes[4].offset = offsetof(struct Vertex, color);
    // Instance Model Matrix - column 0 (location 5)
    attributes[5].binding = 1;
    attributes[5].location = 5;
    attributes[5].format = VK_FORMAT_R32G32B32A32_SFLOAT;
    attributes[5].offset = offsetof(struct InstanceData, model) + 0 * sizeof(float) * 4;
    // Instance Model Matrix - column 1 (location 6)
    attributes[6].binding = 1;
    attributes[6].location = 6;
    attributes[6].format = VK_FORMAT_R32G32B32A32_SFLOAT;
    attributes[6].offset = offsetof(struct InstanceData, model) + 1 * sizeof(float) * 4;
    // Instance Model Matrix - column 2 (location 7)
    attributes[7].binding = 1;
    attributes[7].location = 7;
    attributes[7].format = VK_FORMAT_R32G32B32A32_SFLOAT;
    attributes[7].offset = offsetof(struct InstanceData, model) + 2 * sizeof(float) * 4;
    // Instance Model Matrix - column 3 (location 8)
    attributes[8].binding = 1;
    attributes[8].location = 8;
    attributes[8].format = VK_FORMAT_R32G32B32A32_SFLOAT;
    attributes[8].offset = offsetof(struct InstanceData, model) + 3 * sizeof(float) * 4;
    // Instance Color (location 9)
    attributes[9].binding = 1;
    attributes[9].location = 9;
    attributes[9].format = VK_FORMAT_R32G32B32A32_SFLOAT;
    attributes[9].offset = offsetof(struct InstanceData, color);

    VkPipelineVertexInputStateCreateInfo vertex_input_info = {};
    vertex_input_info.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertex_input_info.vertexBindingDescriptionCount = 2;
    vertex_input_info.pVertexBindingDescriptions = bindings;
    vertex_input_info.vertexAttributeDescriptionCount = 10;
    vertex_input_info.pVertexAttributeDescriptions = attributes;

    VkPipelineInputAssemblyStateCreateInfo input_assembly = {};
    input_assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    input_assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    input_assembly.primitiveRestartEnable = VK_FALSE;

    // Viewport and scissor will be set dynamically
    VkPipelineViewportStateCreateInfo viewport_state = {};
    viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewport_state.viewportCount = 1;
    viewport_state.pViewports = NULL;  // Will be set dynamically
    viewport_state.scissorCount = 1;
    viewport_state.pScissors = NULL;   // Will be set dynamically

    VkPipelineRasterizationStateCreateInfo rasterizer = {};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth = 1.0f;
    rasterizer.cullMode = VK_CULL_MODE_NONE;  // Disable culling to debug
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.depthBiasEnable = VK_FALSE;

    VkPipelineMultisampleStateCreateInfo multisampling = {};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable = VK_FALSE;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState color_blend_opaque = {};
    color_blend_opaque.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    color_blend_opaque.blendEnable = VK_FALSE;

    VkPipelineColorBlendAttachmentState color_blend_transparent = {};
    color_blend_transparent.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    color_blend_transparent.blendEnable = VK_TRUE;
    color_blend_transparent.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    color_blend_transparent.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    color_blend_transparent.colorBlendOp = VK_BLEND_OP_ADD;
    color_blend_transparent.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    color_blend_transparent.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    color_blend_transparent.alphaBlendOp = VK_BLEND_OP_ADD;

    VkPipelineColorBlendStateCreateInfo color_blending_opaque = {};
    color_blending_opaque.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    color_blending_opaque.logicOpEnable = VK_FALSE;
    color_blending_opaque.attachmentCount = 1;
    color_blending_opaque.pAttachments = &color_blend_opaque;

    VkPipelineColorBlendStateCreateInfo color_blending_transparent = {};
    color_blending_transparent.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    color_blending_transparent.logicOpEnable = VK_FALSE;
    color_blending_transparent.attachmentCount = 1;
    color_blending_transparent.pAttachments = &color_blend_transparent;

    // Push constants: view-projection matrix + camera position
    struct PushConstantsData {
        mat4 view_proj;
        float camera_pos[4];
    };
    VkPushConstantRange push_range = {};
    push_range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    push_range.offset = 0;
    push_range.size = sizeof(struct PushConstantsData);

    VkPipelineLayoutCreateInfo pipeline_layout_info = {};
    pipeline_layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    VkDescriptorSetLayout set_layouts[3] = {
        vk_ctx->material_descriptor_set_layout,  // set 0
        vk_ctx->lighting_descriptor_set_layout,  // set 1
        vk_ctx->ibl_descriptor_set_layout        // set 2
    };
    pipeline_layout_info.setLayoutCount = 3;
    pipeline_layout_info.pSetLayouts = set_layouts;
    pipeline_layout_info.pushConstantRangeCount = 1;
    pipeline_layout_info.pPushConstantRanges = &push_range;

    if (vkCreatePipelineLayout(vk_ctx->device, &pipeline_layout_info, NULL, &vk_ctx->pipeline_layout) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create pipeline layout\n");
        free(vert_shader_code.data);
        free(frag_shader_code.data);
        vkDestroyShaderModule(vk_ctx->device, vert_shader_module, NULL);
        vkDestroyShaderModule(vk_ctx->device, frag_shader_module, NULL);
        return;
    }

    // Depth/stencil state
    VkPipelineDepthStencilStateCreateInfo depth_stencil_opaque = {};
    depth_stencil_opaque.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depth_stencil_opaque.depthTestEnable = VK_TRUE;
    depth_stencil_opaque.depthWriteEnable = VK_TRUE;
    depth_stencil_opaque.depthCompareOp = VK_COMPARE_OP_LESS;
    depth_stencil_opaque.depthBoundsTestEnable = VK_FALSE;
    depth_stencil_opaque.stencilTestEnable = VK_FALSE;

    VkPipelineDepthStencilStateCreateInfo depth_stencil_transparent = depth_stencil_opaque;
    depth_stencil_transparent.depthWriteEnable = VK_FALSE;

    // Dynamic state for viewport and scissor - allows resize without pipeline recreation
    VkDynamicState dynamic_states[] = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR
    };
    VkPipelineDynamicStateCreateInfo dynamic_state = {};
    dynamic_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamic_state.dynamicStateCount = 2;
    dynamic_state.pDynamicStates = dynamic_states;

    VkGraphicsPipelineCreateInfo pipeline_info = {};
    pipeline_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipeline_info.stageCount = 2;
    pipeline_info.pStages = shader_stages;
    pipeline_info.pVertexInputState = &vertex_input_info;
    pipeline_info.pInputAssemblyState = &input_assembly;
    pipeline_info.pViewportState = &viewport_state;
    pipeline_info.pRasterizationState = &rasterizer;
    pipeline_info.pMultisampleState = &multisampling;
    // Create opaque pipeline
    pipeline_info.pDepthStencilState = &depth_stencil_opaque;
    pipeline_info.pColorBlendState = &color_blending_opaque;
    pipeline_info.pDynamicState = &dynamic_state;
    pipeline_info.layout = vk_ctx->pipeline_layout;
    pipeline_info.renderPass = vk_ctx->render_pass;
    pipeline_info.subpass = 0;

    if (vkCreateGraphicsPipelines(vk_ctx->device, VK_NULL_HANDLE, 1, &pipeline_info, NULL, &vk_ctx->graphics_pipeline) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create opaque graphics pipeline\n");
    }

    // Create transparent pipeline
    pipeline_info.pDepthStencilState = &depth_stencil_transparent;
    pipeline_info.pColorBlendState = &color_blending_transparent;
    if (vkCreateGraphicsPipelines(vk_ctx->device, VK_NULL_HANDLE, 1, &pipeline_info, NULL, &vk_ctx->graphics_pipeline_transparent) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create transparent graphics pipeline\n");
    }

    vkDestroyShaderModule(vk_ctx->device, frag_shader_module, NULL);
    vkDestroyShaderModule(vk_ctx->device, vert_shader_module, NULL);
    free(vert_shader_code.data);
    free(frag_shader_code.data);
}

static void create_command_pool() {
    uint32_t graphics_family = find_graphics_family();

    VkCommandPoolCreateInfo pool_info = {};
    pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pool_info.queueFamilyIndex = graphics_family;

    if (vkCreateCommandPool(vk_ctx->device, &pool_info, NULL, &vk_ctx->command_pool) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create command pool\n");
        return;
    }
}

static void create_command_buffers() {
    uint32_t swapchain_image_count = 0;
    vkGetSwapchainImagesKHR(vk_ctx->device, vk_ctx->swapchain, &swapchain_image_count, NULL);

    vk_ctx->command_buffers = (VkCommandBuffer*)malloc(swapchain_image_count * sizeof(VkCommandBuffer));

    VkCommandBufferAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    alloc_info.commandPool = vk_ctx->command_pool;
    alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc_info.commandBufferCount = swapchain_image_count;

    if (vkAllocateCommandBuffers(vk_ctx->device, &alloc_info, vk_ctx->command_buffers) != VK_SUCCESS) {
        fprintf(stderr, "Failed to allocate command buffers\n");
        return;
    }
}

static void create_sync_objects() {
    vk_ctx->image_available_semaphores = (VkSemaphore*)malloc(MAX_FRAMES_IN_FLIGHT * sizeof(VkSemaphore));
    vk_ctx->render_finished_semaphores = (VkSemaphore*)malloc(MAX_FRAMES_IN_FLIGHT * sizeof(VkSemaphore));
    vk_ctx->in_flight_fences = (VkFence*)malloc(MAX_FRAMES_IN_FLIGHT * sizeof(VkFence));

    VkSemaphoreCreateInfo semaphore_info = {};
    semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo fence_info = {};
    fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fence_info.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        if (vkCreateSemaphore(vk_ctx->device, &semaphore_info, NULL, &vk_ctx->image_available_semaphores[i]) != VK_SUCCESS ||
            vkCreateSemaphore(vk_ctx->device, &semaphore_info, NULL, &vk_ctx->render_finished_semaphores[i]) != VK_SUCCESS ||
            vkCreateFence(vk_ctx->device, &fence_info, NULL, &vk_ctx->in_flight_fences[i]) != VK_SUCCESS) {
            fprintf(stderr, "Failed to create synchronization objects for a frame\n");
            return;
        }
    }
}

static void update_lighting_ubo(uint32_t frame_index) {
    if (!vk_ctx) return;
    if (frame_index >= MAX_FRAMES_IN_FLIGHT) return;
    if (!vk_ctx->lighting_ubo_mapped[frame_index]) return;

    uint32_t version = GetLightingUBOVersion();
    if (vk_ctx->lighting_ubo_uploaded_version[frame_index] == version) {
        return;
    }

    const struct LightingUBOData* data = GetLightingUBOData();
    if (!data) return;

    memcpy(vk_ctx->lighting_ubo_mapped[frame_index], data, sizeof(struct LightingUBOData));
    vk_ctx->lighting_ubo_uploaded_version[frame_index] = version;
}

int InitVulkan(GLFWwindow* window, int width, int height) {
    vk_ctx = (struct VulkanContext*)malloc(sizeof(struct VulkanContext));
    if (!vk_ctx) {
        fprintf(stderr, "Failed to allocate Vulkan context\n");
        return 0;
    }
    
    memset(vk_ctx, 0, sizeof(struct VulkanContext));
    
#ifdef DEBUG
    vk_ctx->enable_validation_layers = 1;
    vk_ctx->validation_layers = validation_layers;
    vk_ctx->validation_layer_count = sizeof(validation_layers) / sizeof(validation_layers[0]);
#else
    vk_ctx->enable_validation_layers = 0;
#endif
    
    vk_ctx->device_extensions = device_extensions;
    vk_ctx->device_extension_count = sizeof(device_extensions) / sizeof(device_extensions[0]);
    
    create_instance();
    setup_debug_messenger();
    create_surface(window);
    pick_physical_device();
    create_logical_device();
    create_swapchain(width, height);
    create_image_views();
    create_render_pass();
    create_preview_render_pass();
    create_preview_sampler();
    create_command_pool();
    create_descriptor_set_layout();
    create_lighting_descriptor_set_layout();
    create_ibl_descriptor_set_layout();
    create_descriptor_pool();
    create_default_textures();
    create_default_descriptor_set();
    create_lighting_descriptors();
    create_default_ibl_resources();
    create_ibl_descriptor_pool();
    create_ibl_descriptor_set();
    create_instance_buffer();
    create_graphics_pipeline();
    create_depth_resources();
    create_framebuffers();
    create_vertex_buffer();
    create_index_buffer();
    create_command_buffers();
    create_sync_objects();

    // Initialize debug renderer for debug visualizations
    InitDebugRenderer(vk_ctx->device, vk_ctx->physical_device,
                      vk_ctx->render_pass, vk_ctx->material_descriptor_set_layout);

    LOG_SYSTEM("Vulkan initialized successfully\n");
    return 1;
}

void CleanupVulkan() {
    if (!vk_ctx) return;

    // Cleanup debug renderer
    CleanupDebugRenderer(vk_ctx->device);

    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        if (vk_ctx->in_flight_fences && vk_ctx->in_flight_fences[i] != VK_NULL_HANDLE) {
            vkDestroyFence(vk_ctx->device, vk_ctx->in_flight_fences[i], NULL);
        }
        if (vk_ctx->render_finished_semaphores && vk_ctx->render_finished_semaphores[i] != VK_NULL_HANDLE) {
            vkDestroySemaphore(vk_ctx->device, vk_ctx->render_finished_semaphores[i], NULL);
        }
        if (vk_ctx->image_available_semaphores && vk_ctx->image_available_semaphores[i] != VK_NULL_HANDLE) {
            vkDestroySemaphore(vk_ctx->device, vk_ctx->image_available_semaphores[i], NULL);
        }
    }
    
    if (vk_ctx->in_flight_fences) {
        free(vk_ctx->in_flight_fences);
    }
    if (vk_ctx->render_finished_semaphores) {
        free(vk_ctx->render_finished_semaphores);
    }
    if (vk_ctx->image_available_semaphores) {
        free(vk_ctx->image_available_semaphores);
    }

    // Cleanup vertex and index buffers
    if (vk_ctx->index_buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(vk_ctx->device, vk_ctx->index_buffer, NULL);
    }
    if (vk_ctx->index_buffer_memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, vk_ctx->index_buffer_memory, NULL);
    }
    if (vk_ctx->vertex_buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(vk_ctx->device, vk_ctx->vertex_buffer, NULL);
    }
    if (vk_ctx->vertex_buffer_memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, vk_ctx->vertex_buffer_memory, NULL);
    }

    // Cleanup meshes
    for (uint32_t i = 0; i < vk_ctx->mesh_count; i++) {
        DestroyMesh((int32_t)i);
    }

    // Cleanup materials (frees per-material UBOs)
    for (uint32_t i = 0; i < vk_ctx->material_count; i++) {
        DestroyMaterial((int32_t)i);
    }
    
    // Cleanup textures
    for (uint32_t i = 0; i < vk_ctx->texture_count; i++) {
        DestroyTexture((int32_t)i);
    }
    
    // Cleanup default white texture
    if (vk_ctx->default_white_texture.sampler != VK_NULL_HANDLE) {
        vkDestroySampler(vk_ctx->device, vk_ctx->default_white_texture.sampler, NULL);
    }
    if (vk_ctx->default_white_texture.view != VK_NULL_HANDLE) {
        vkDestroyImageView(vk_ctx->device, vk_ctx->default_white_texture.view, NULL);
    }
    if (vk_ctx->default_white_texture.image != VK_NULL_HANDLE) {
        vkDestroyImage(vk_ctx->device, vk_ctx->default_white_texture.image, NULL);
    }
    if (vk_ctx->default_white_texture.memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, vk_ctx->default_white_texture.memory, NULL);
    }

    // Cleanup default normal texture
    if (vk_ctx->default_normal_texture.sampler != VK_NULL_HANDLE) {
        vkDestroySampler(vk_ctx->device, vk_ctx->default_normal_texture.sampler, NULL);
    }
    if (vk_ctx->default_normal_texture.view != VK_NULL_HANDLE) {
        vkDestroyImageView(vk_ctx->device, vk_ctx->default_normal_texture.view, NULL);
    }
    if (vk_ctx->default_normal_texture.image != VK_NULL_HANDLE) {
        vkDestroyImage(vk_ctx->device, vk_ctx->default_normal_texture.image, NULL);
    }
    if (vk_ctx->default_normal_texture.memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, vk_ctx->default_normal_texture.memory, NULL);
    }

    destroy_cubemap(&vk_ctx->env_prefiltered_cubemap);
    destroy_cubemap(&vk_ctx->env_irradiance_cubemap);
    destroy_texture_resource(&vk_ctx->brdf_lut_texture);
    
    // Cleanup instance buffer
    if (vk_ctx->instance_staging_memory != VK_NULL_HANDLE) {
        vkUnmapMemory(vk_ctx->device, vk_ctx->instance_staging_memory);
        vk_ctx->instance_data_mapped = NULL;
    }
    if (vk_ctx->instance_staging_buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(vk_ctx->device, vk_ctx->instance_staging_buffer, NULL);
    }
    if (vk_ctx->instance_staging_memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, vk_ctx->instance_staging_memory, NULL);
    }
    if (vk_ctx->instance_buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(vk_ctx->device, vk_ctx->instance_buffer, NULL);
    }
    if (vk_ctx->instance_buffer_memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, vk_ctx->instance_buffer_memory, NULL);
    }
    
    // Cleanup lighting UBO resources
    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        if (vk_ctx->lighting_uniform_memories[i] != VK_NULL_HANDLE && vk_ctx->lighting_ubo_mapped[i]) {
            vkUnmapMemory(vk_ctx->device, vk_ctx->lighting_uniform_memories[i]);
            vk_ctx->lighting_ubo_mapped[i] = NULL;
        }
        if (vk_ctx->lighting_uniform_buffers[i] != VK_NULL_HANDLE) {
            vkDestroyBuffer(vk_ctx->device, vk_ctx->lighting_uniform_buffers[i], NULL);
            vk_ctx->lighting_uniform_buffers[i] = VK_NULL_HANDLE;
        }
        if (vk_ctx->lighting_uniform_memories[i] != VK_NULL_HANDLE) {
            vkFreeMemory(vk_ctx->device, vk_ctx->lighting_uniform_memories[i], NULL);
            vk_ctx->lighting_uniform_memories[i] = VK_NULL_HANDLE;
        }
        vk_ctx->lighting_ubo_uploaded_version[i] = 0;
    }
    if (vk_ctx->lighting_descriptor_pool != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(vk_ctx->device, vk_ctx->lighting_descriptor_pool, NULL);
        vk_ctx->lighting_descriptor_pool = VK_NULL_HANDLE;
    }
    if (vk_ctx->lighting_descriptor_set_layout != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(vk_ctx->device, vk_ctx->lighting_descriptor_set_layout, NULL);
        vk_ctx->lighting_descriptor_set_layout = VK_NULL_HANDLE;
    }
    if (vk_ctx->ibl_descriptor_pool != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(vk_ctx->device, vk_ctx->ibl_descriptor_pool, NULL);
        vk_ctx->ibl_descriptor_pool = VK_NULL_HANDLE;
    }
    if (vk_ctx->ibl_descriptor_set_layout != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(vk_ctx->device, vk_ctx->ibl_descriptor_set_layout, NULL);
        vk_ctx->ibl_descriptor_set_layout = VK_NULL_HANDLE;
    }

    // Cleanup descriptor pool and layout
    if (vk_ctx->descriptor_pool != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(vk_ctx->device, vk_ctx->descriptor_pool, NULL);
    }
    if (vk_ctx->material_descriptor_set_layout != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(vk_ctx->device, vk_ctx->material_descriptor_set_layout, NULL);
    }
    if (vk_ctx->default_material_uniform_buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(vk_ctx->device, vk_ctx->default_material_uniform_buffer, NULL);
        vk_ctx->default_material_uniform_buffer = VK_NULL_HANDLE;
    }
    if (vk_ctx->default_material_uniform_memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, vk_ctx->default_material_uniform_memory, NULL);
        vk_ctx->default_material_uniform_memory = VK_NULL_HANDLE;
    }

    if (vk_ctx->command_pool != VK_NULL_HANDLE) {
        vkDestroyCommandPool(vk_ctx->device, vk_ctx->command_pool, NULL);
    }
    
    if (vk_ctx->swapchain_framebuffers) {
        uint32_t swapchain_image_count = 0;
        vkGetSwapchainImagesKHR(vk_ctx->device, vk_ctx->swapchain, &swapchain_image_count, NULL);
        for (uint32_t i = 0; i < swapchain_image_count; i++) {
            if (vk_ctx->swapchain_framebuffers[i] != VK_NULL_HANDLE) {
                vkDestroyFramebuffer(vk_ctx->device, vk_ctx->swapchain_framebuffers[i], NULL);
            }
        }
        free(vk_ctx->swapchain_framebuffers);
    }

    // Cleanup depth resources
    if (vk_ctx->depth_image_view != VK_NULL_HANDLE) {
        vkDestroyImageView(vk_ctx->device, vk_ctx->depth_image_view, NULL);
    }
    if (vk_ctx->depth_image != VK_NULL_HANDLE) {
        vkDestroyImage(vk_ctx->device, vk_ctx->depth_image, NULL);
    }
    if (vk_ctx->depth_image_memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, vk_ctx->depth_image_memory, NULL);
    }

    if (vk_ctx->graphics_pipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(vk_ctx->device, vk_ctx->graphics_pipeline, NULL);
    }
    if (vk_ctx->graphics_pipeline_transparent != VK_NULL_HANDLE) {
        vkDestroyPipeline(vk_ctx->device, vk_ctx->graphics_pipeline_transparent, NULL);
    }
    
    if (vk_ctx->pipeline_layout != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(vk_ctx->device, vk_ctx->pipeline_layout, NULL);
    }

    if (vk_ctx->preview_sampler != VK_NULL_HANDLE) {
        vkDestroySampler(vk_ctx->device, vk_ctx->preview_sampler, NULL);
        vk_ctx->preview_sampler = VK_NULL_HANDLE;
    }
    
    if (vk_ctx->render_pass != VK_NULL_HANDLE) {
        vkDestroyRenderPass(vk_ctx->device, vk_ctx->render_pass, NULL);
    }

    if (vk_ctx->preview_render_pass != VK_NULL_HANDLE) {
        vkDestroyRenderPass(vk_ctx->device, vk_ctx->preview_render_pass, NULL);
        vk_ctx->preview_render_pass = VK_NULL_HANDLE;
    }
    
    if (vk_ctx->swapchain_image_views) {
        uint32_t swapchain_image_count = 0;
        vkGetSwapchainImagesKHR(vk_ctx->device, vk_ctx->swapchain, &swapchain_image_count, NULL);
        for (uint32_t i = 0; i < swapchain_image_count; i++) {
            if (vk_ctx->swapchain_image_views[i] != VK_NULL_HANDLE) {
                vkDestroyImageView(vk_ctx->device, vk_ctx->swapchain_image_views[i], NULL);
            }
        }
        free(vk_ctx->swapchain_image_views);
    }
    
    if (vk_ctx->swapchain_images) {
        free(vk_ctx->swapchain_images);
    }
    
    if (vk_ctx->swapchain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(vk_ctx->device, vk_ctx->swapchain, NULL);
    }
    
    if (vk_ctx->device != VK_NULL_HANDLE) {
        vkDestroyDevice(vk_ctx->device, NULL);
    }
    
    if (vk_ctx->debug_messenger != VK_NULL_HANDLE) {
        DestroyDebugUtilsMessengerEXT(vk_ctx->instance, vk_ctx->debug_messenger, NULL);
    }
    
    if (vk_ctx->surface != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(vk_ctx->instance, vk_ctx->surface, NULL);
    }
    
    if (vk_ctx->instance != VK_NULL_HANDLE) {
        vkDestroyInstance(vk_ctx->instance, NULL);
    }
    
    free(vk_ctx);
    vk_ctx = NULL;
}

// Batch structure for instanced rendering
struct MeshBatch {
    int32_t mesh_index;        // -1 for default cube
    uint32_t instance_start;   // Start index in instance buffer
    uint32_t instance_count;   // Number of instances
    int32_t material_index;    // Material to bind
};

#define MAX_BATCHES 256
static struct MeshBatch g_batches[MAX_BATCHES];
static uint32_t g_batch_count = 0;

static int compare_instance_mesh_index(const void* a, const void* b) {
    const struct InstanceData* ia = (const struct InstanceData*)a;
    const struct InstanceData* ib = (const struct InstanceData*)b;
    int32_t ma = ia->material_id;
    int32_t mb = ib->material_id;
    if (ma < mb) return -1;
    if (ma > mb) return 1;
    return 0;
}

// Callback context for collecting entity instance data
struct CollectContext {
    mat4 view_proj;
};

static void collect_entity_instance(struct EntityManager* em, struct EntityHandle handle, void* user_data) {
    (void)user_data;  // view_proj not needed for instance data collection
    
    struct PositionComponent* pos = GetPositionComponent(em, handle);
    struct RenderComponent* render = GetRenderComponent(em, handle);
    if (!pos || !render) return;

    // Build model matrix
    mat4 model;
    Mat4Identity(model);
    Mat4Translate(model, pos->x, pos->y, pos->z);

    // Rotate 180 degrees around Z axis to flip glTF models right-side up
    if (render->mesh_index >= 0) {
        Mat4RotateZ(model, 3.14159f);  // π radians = 180 degrees
    }

    Mat4Scale(model, render->size, render->size, render->size);

    // Entity color
    float color[4] = {render->r, render->g, render->b, render->a};

    // Add to instance buffer
    AddInstance(model, color, render->mesh_index);
}

static void collect_le_entity_instance(struct LEEntity* entity, struct LEEntityHandle handle, void* user_data) {
    struct LevelData* level = (struct LevelData*)user_data;
    if (!level || !entity) return;
    if (!entity->active) return;

    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    struct LERenderComponent* render = GetLERender(&level->entity_table, &level->components, handle);
    if (!transform || !render) return;
    if (!render->header.enabled || !render->visible) return;

    mat4 entity_model;
    // Use world matrix from hierarchy component if available
    struct HierarchyComponent* hier = GetLEHierarchy(&level->entity_table, &level->components, handle);
    if (hier && !hier->dirty) {
        // Copy world matrix directly from hierarchy component
        memcpy(entity_model, hier->world_matrix, sizeof(mat4));
    } else {
        // Fallback: compute from local transform (for entities without hierarchy or dirty transforms)
        Mat4Identity(entity_model);
        Mat4Translate(entity_model, transform->position[0], transform->position[1], transform->position[2]);
        // Apply Euler rotations around world axes (Z, Y, X order).
        Mat4RotateZ(entity_model, transform->rotation[2]);
        Mat4RotateY(entity_model, transform->rotation[1]);
        Mat4RotateX(entity_model, transform->rotation[0]);
        Mat4Scale(entity_model, transform->scale[0], transform->scale[1], transform->scale[2]);
    }

    if (render->model_path[0] != '\0') {
        const struct ModelDrawItem* items = NULL;
        uint32_t item_count = 0;
        if (GetOrLoadModelDrawItems(render->model_path, &items, &item_count) && items && item_count > 0) {
            for (uint32_t i = 0; i < item_count; i++) {
                mat4 combined;
                Mat4Multiply(entity_model, items[i].node_transform, combined);
                AddInstance(combined, render->color, items[i].mesh_index);
            }
            return;
        }

        const struct GLTFModel* gltf = NULL;
        if (GetOrLoadModel(render->model_path, &gltf) && gltf && gltf->mesh_count > 0) {
            for (uint32_t i = 0; i < gltf->mesh_count; i++) {
                int32_t mesh_index = gltf->mesh_indices[i];
                AddInstance(entity_model, render->color, mesh_index);
            }
            return;
        }
    }

    AddInstance(entity_model, render->color, render->mesh_index);
}

static void BuildInstanceTransformMatrix(mat4 out, const struct InstanceTransform* transform) {
    if (!out || !transform) return;

    Mat4Identity(out);
    Mat4Translate(out, transform->position[0], transform->position[1], transform->position[2]);
    Mat4RotateZ(out, transform->rotation[2]);
    Mat4RotateY(out, transform->rotation[1]);
    Mat4RotateX(out, transform->rotation[0]);
    Mat4Scale(out, transform->scale[0], transform->scale[1], transform->scale[2]);
}

static void collect_le_instanced_mesh(struct LEEntity* entity, struct LEEntityHandle handle, void* user_data) {
    struct LevelData* level = (struct LevelData*)user_data;
    if (!level || !entity) return;
    if (!entity->active) return;

    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    struct InstancedMeshComponent* instanced = GetLEInstancedMesh(&level->entity_table, &level->components, handle);
    if (!instanced) return;
    if (!instanced->header.enabled || !instanced->visible) return;

    mat4 entity_model;
    struct HierarchyComponent* hier = GetLEHierarchy(&level->entity_table, &level->components, handle);
    if (hier && !hier->dirty) {
        memcpy(entity_model, hier->world_matrix, sizeof(mat4));
    } else if (transform) {
        Mat4Identity(entity_model);
        Mat4Translate(entity_model, transform->position[0], transform->position[1], transform->position[2]);
        Mat4RotateZ(entity_model, transform->rotation[2]);
        Mat4RotateY(entity_model, transform->rotation[1]);
        Mat4RotateX(entity_model, transform->rotation[0]);
        Mat4Scale(entity_model, transform->scale[0], transform->scale[1], transform->scale[2]);
    } else {
        Mat4Identity(entity_model);
    }

    const struct ModelDrawItem* items = NULL;
    uint32_t item_count = 0;
    int use_items = 0;

    const struct GLTFModel* gltf = NULL;
    int use_gltf = 0;

    if (instanced->model_path[0] != '\0') {
        if (GetOrLoadModelDrawItems(instanced->model_path, &items, &item_count) && items && item_count > 0) {
            use_items = 1;
        } else if (GetOrLoadModel(instanced->model_path, &gltf) && gltf && gltf->mesh_count > 0) {
            use_gltf = 1;
        }
    }

    for (int i = 0; i < instanced->transform_count; i++) {
        mat4 instance_local;
        mat4 instance_world;
        BuildInstanceTransformMatrix(instance_local, &instanced->transforms[i]);
        Mat4Multiply(entity_model, instance_local, instance_world);

        if (use_items) {
            for (uint32_t j = 0; j < item_count; j++) {
                mat4 combined;
                Mat4Multiply(instance_world, items[j].node_transform, combined);
                AddInstance(combined, instanced->base_color, items[j].mesh_index);
            }
            continue;
        }

        if (use_gltf) {
            for (uint32_t j = 0; j < gltf->mesh_count; j++) {
                int32_t mesh_index = gltf->mesh_indices[j];
                AddInstance(instance_world, instanced->base_color, mesh_index);
            }
            continue;
        }

        AddInstance(instance_world, instanced->base_color, instanced->mesh_index);
    }
}

struct PushConstantsData {
    mat4 view_proj;
    float camera_pos[4];
};

static void record_scene_draws(VkCommandBuffer command_buffer, const mat4 view_proj, const float* camera_pos) {
    struct PushConstantsData pc_data;
    memcpy(pc_data.view_proj, view_proj, sizeof(mat4));
    pc_data.camera_pos[0] = camera_pos ? camera_pos[0] : 0.0f;
    pc_data.camera_pos[1] = camera_pos ? camera_pos[1] : 0.0f;
    pc_data.camera_pos[2] = camera_pos ? camera_pos[2] : 0.0f;
    pc_data.camera_pos[3] = 1.0f;

    vkCmdPushConstants(command_buffer, vk_ctx->pipeline_layout,
                       VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(pc_data), &pc_data);

    // Collect all entity instances
    BeginInstanceBatch();
    IterateAllEntities(&rami->entityManager, collect_entity_instance, NULL);
    if (g_editor_state.level) {
        // Update all dirty hierarchy transforms before rendering
        UpdateAllDirtyTransforms(g_editor_state.level);
        IterateLEEntitiesWithComponent(&g_editor_state.level->entity_table, Component_Render,
                                       collect_le_entity_instance, g_editor_state.level);
        IterateLEEntitiesWithComponent(&g_editor_state.level->entity_table, Component_InstancedMesh,
                                       collect_le_instanced_mesh, g_editor_state.level);
    }
    EndInstanceBatch();

    // If we have instances to render
    uint32_t instance_count = GetInstanceCount();
    if (instance_count > 0) {
        // Bind instance buffer (shared by all draw calls)
        VkBuffer instance_buffers[] = {vk_ctx->instance_buffer};
        VkDeviceSize instance_offsets[] = {0};
        vkCmdBindVertexBuffers(command_buffer, 1, 1, instance_buffers, instance_offsets);

        for (int pass = 0; pass < 2; pass++) {
            int draw_transparent = (pass == 1);
            VkPipeline pipeline = draw_transparent ? vk_ctx->graphics_pipeline_transparent : vk_ctx->graphics_pipeline;
            if (pipeline == VK_NULL_HANDLE) continue;
            vkCmdBindPipeline(command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);

            VkDescriptorSet lighting_set = vk_ctx->lighting_descriptor_sets[vk_ctx->current_frame];
            if (lighting_set != VK_NULL_HANDLE) {
                vkCmdBindDescriptorSets(command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                        vk_ctx->pipeline_layout, 1, 1, &lighting_set, 0, NULL);
            }
            VkDescriptorSet ibl_set = vk_ctx->ibl_descriptor_set;
            if (ibl_set != VK_NULL_HANDLE) {
                vkCmdBindDescriptorSets(command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                        vk_ctx->pipeline_layout, 2, 1, &ibl_set, 0, NULL);
            }

            // Draw instance batches (instances are sorted by mesh_index in EndInstanceBatch)
            for (uint32_t batch_idx = 0; batch_idx < g_batch_count; batch_idx++) {
                struct MeshBatch* batch = &g_batches[batch_idx];
                int32_t mesh_index = batch->mesh_index;
                uint32_t batch_start = batch->instance_start;
                uint32_t batch_count = batch->instance_count;

                int alpha_mode = 0;
                if (mesh_index >= 0 && mesh_index < (int32_t)vk_ctx->mesh_count) {
                    struct Mesh* mesh = &vk_ctx->meshes[mesh_index];
                    if (mesh->material_index >= 0 && mesh->material_index < (int32_t)vk_ctx->material_count) {
                        alpha_mode = vk_ctx->materials[mesh->material_index].alpha_mode;
                    }
                }
                if (draw_transparent != (alpha_mode == 2)) {
                    continue;
                }

                if (mesh_index >= 0 && mesh_index < (int32_t)vk_ctx->mesh_count) {
                    struct Mesh* mesh = &vk_ctx->meshes[mesh_index];
                    if (!mesh->vertex_buffer || !mesh->index_buffer) continue;

                    VkBuffer vertex_buffers[] = {mesh->vertex_buffer};
                    VkDeviceSize vertex_offsets[] = {0};
                    vkCmdBindVertexBuffers(command_buffer, 0, 1, vertex_buffers, vertex_offsets);
                    vkCmdBindIndexBuffer(command_buffer, mesh->index_buffer, 0, VK_INDEX_TYPE_UINT32);

                    VkDescriptorSet material_set = vk_ctx->default_descriptor_set;
                    if (mesh->material_index >= 0 && mesh->material_index < (int32_t)vk_ctx->material_count) {
                        struct PBRMaterial* material = &vk_ctx->materials[mesh->material_index];
                        if (material->descriptor_set) {
                            material_set = material->descriptor_set;
                        }
                    }
                    vkCmdBindDescriptorSets(command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                            vk_ctx->pipeline_layout, 0, 1, &material_set, 0, NULL);

                    vkCmdDrawIndexed(command_buffer, mesh->index_count, batch_count, 0, 0, batch_start);
                } else {
                    if (!vk_ctx->vertex_buffer || !vk_ctx->index_buffer) continue;
                    VkBuffer vertex_buffers[] = {vk_ctx->vertex_buffer};
                    VkDeviceSize vertex_offsets[] = {0};
                    vkCmdBindVertexBuffers(command_buffer, 0, 1, vertex_buffers, vertex_offsets);
                    vkCmdBindIndexBuffer(command_buffer, vk_ctx->index_buffer, 0, VK_INDEX_TYPE_UINT32);
                    vkCmdBindDescriptorSets(command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                            vk_ctx->pipeline_layout, 0, 1, &vk_ctx->default_descriptor_set, 0, NULL);
                    vkCmdDrawIndexed(command_buffer, vk_ctx->index_count, batch_count, 0, 0, batch_start);
                }
            }
        }
    }
}

static void record_command_buffer(VkCommandBuffer command_buffer, uint32_t image_index) {
    VkCommandBufferBeginInfo begin_info = {};
    begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    if (vkBeginCommandBuffer(command_buffer, &begin_info) != VK_SUCCESS) {
        fprintf(stderr, "Failed to begin recording command buffer\n");
        return;
    }

    VkRenderPassBeginInfo render_pass_info = {};
    render_pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    render_pass_info.renderPass = vk_ctx->render_pass;
    render_pass_info.framebuffer = vk_ctx->swapchain_framebuffers[image_index];
    render_pass_info.renderArea.offset.x = 0;
    render_pass_info.renderArea.offset.y = 0;
    render_pass_info.renderArea.extent = vk_ctx->swapchain_extent;

    VkClearValue clear_values[2];
    float clear_r = 0.0f;
    float clear_g = 0.0f;
    float clear_b = 0.0f;
    if (rami) {
        clear_r = rami->backgroundColor[0];
        clear_g = rami->backgroundColor[1];
        clear_b = rami->backgroundColor[2];
    }
    clear_values[0].color = {{clear_r, clear_g, clear_b, 1.0f}};
    clear_values[1].depthStencil = {1.0f, 0};
    render_pass_info.clearValueCount = 2;
    render_pass_info.pClearValues = clear_values;

    vkCmdBeginRenderPass(command_buffer, &render_pass_info, VK_SUBPASS_CONTENTS_INLINE);

    // Set dynamic viewport and scissor
    VkViewport viewport = {};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = (float)vk_ctx->swapchain_extent.width;
    viewport.height = (float)vk_ctx->swapchain_extent.height;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(command_buffer, 0, 1, &viewport);

    VkRect2D scissor = {};
    scissor.offset.x = 0;
    scissor.offset.y = 0;
    scissor.extent = vk_ctx->swapchain_extent;
    vkCmdSetScissor(command_buffer, 0, 1, &scissor);

    // Calculate view-projection matrix from camera
    mat4 view, projection, view_proj;
    float aspect_ratio = (float)vk_ctx->swapchain_extent.width / (float)vk_ctx->swapchain_extent.height;
    
    if (g_camera_system.level) {
        GetCameraViewMatrix(view);
        GetCameraProjectionMatrix(aspect_ratio, projection);
    } else {
        // Calculate target from position + front
        float target[3];
        target[0] = rami->camera.position[0] + rami->camera.front[0];
        target[1] = rami->camera.position[1] + rami->camera.front[1];
        target[2] = rami->camera.position[2] + rami->camera.front[2];
        
        Mat4LookAt(rami->camera.position, target, rami->camera.up, view);
        Mat4Perspective(rami->camera.fov, aspect_ratio,
                        rami->camera.near_plane, rami->camera.far_plane, projection);
    }
    
    Mat4Multiply(projection, view, view_proj);

    float camera_pos[3];
    if (g_camera_system.level) {
        GetCameraPosition(camera_pos);
    } else {
        camera_pos[0] = rami->camera.position[0];
        camera_pos[1] = rami->camera.position[1];
        camera_pos[2] = rami->camera.position[2];
    }

    record_scene_draws(command_buffer, view_proj, camera_pos);

    // Render debug lines (grid, axes, etc.)
    if (IsDebugRendererInitialized()) {
        BeginDebugFrame();
        if (g_debug_render.show_grid) {
            AddDebugGrid(g_debug_render.grid_size, g_debug_render.grid_spacing);
        }
        if (g_debug_render.show_origin_axes) {
            float origin[3] = {0.0f, 0.0f, 0.0f};
            AddDebugAxes(origin, 5.0f);
        }
        if (g_debug_render.show_light_gizmos && g_editor_state.level) {
            add_light_debug_gizmos(g_editor_state.level);
        }
        if (g_editor_state.level) {
            AddAllEntityOriginMarkers(g_editor_state.level, g_editor_state.selected, 0.5f);
        }
        // Render level camera frustum when using editor camera
        if (g_debug_render.show_camera_frustum && g_camera_system.use_editor_camera) {
            mat4 level_view, level_proj;
            float aspect = (float)vk_ctx->swapchain_extent.width / (float)vk_ctx->swapchain_extent.height;
            if (GetLevelCameraViewMatrix(level_view) && GetLevelCameraProjectionMatrix(aspect, level_proj)) {
                float frustum_color[3] = {1.0f, 0.8f, 0.2f};  // Yellow/orange
                AddDebugFrustum(level_view, level_proj, frustum_color);
            }
        }
        if (g_debug_render.show_camera_frustum) {
            RenderCameraPreviewFrustums();
        }
        RenderDebugLines(command_buffer, (const float*)view_proj);
    }

    // Render ImGui on top of game objects
    RenderImGuiDrawData(command_buffer);

    vkCmdEndRenderPass(command_buffer);

    if (vkEndCommandBuffer(command_buffer) != VK_SUCCESS) {
        fprintf(stderr, "Failed to record command buffer\n");
        return;
    }
}

int CreateRenderTarget(struct RenderTarget* target, uint32_t width, uint32_t height) {
    if (!vk_ctx || !target || width == 0 || height == 0) return 0;
    if (vk_ctx->preview_render_pass == VK_NULL_HANDLE) return 0;

    memset(target, 0, sizeof(struct RenderTarget));

    create_image(width, height, vk_ctx->swapchain_image_format, VK_IMAGE_TILING_OPTIMAL,
                 VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &target->image, &target->memory);
    if (target->image == VK_NULL_HANDLE || target->memory == VK_NULL_HANDLE) {
        DestroyRenderTarget(target);
        return 0;
    }

    target->view = create_image_view(target->image, vk_ctx->swapchain_image_format, VK_IMAGE_ASPECT_COLOR_BIT);
    if (target->view == VK_NULL_HANDLE) {
        DestroyRenderTarget(target);
        return 0;
    }

    VkFormat depth_format = find_depth_format();
    create_image(width, height, depth_format, VK_IMAGE_TILING_OPTIMAL,
                 VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                 &target->depth_image, &target->depth_memory);
    if (target->depth_image == VK_NULL_HANDLE || target->depth_memory == VK_NULL_HANDLE) {
        DestroyRenderTarget(target);
        return 0;
    }

    target->depth_view = create_image_view(target->depth_image, depth_format, VK_IMAGE_ASPECT_DEPTH_BIT);
    if (target->depth_view == VK_NULL_HANDLE) {
        DestroyRenderTarget(target);
        return 0;
    }

    VkImageView attachments[] = {
        target->view,
        target->depth_view
    };

    VkFramebufferCreateInfo framebuffer_info = {};
    framebuffer_info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    framebuffer_info.renderPass = vk_ctx->preview_render_pass;
    framebuffer_info.attachmentCount = 2;
    framebuffer_info.pAttachments = attachments;
    framebuffer_info.width = width;
    framebuffer_info.height = height;
    framebuffer_info.layers = 1;

    if (vkCreateFramebuffer(vk_ctx->device, &framebuffer_info, NULL, &target->framebuffer) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create preview framebuffer\n");
        DestroyRenderTarget(target);
        return 0;
    }

    if (!rami || !rami->imguiInitialized || vk_ctx->preview_sampler == VK_NULL_HANDLE) {
        fprintf(stderr, "ImGui not initialized for preview render target\n");
        DestroyRenderTarget(target);
        return 0;
    }

    target->descriptor_set = ImGui_ImplVulkan_AddTexture(vk_ctx->preview_sampler, target->view,
                                                         VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    if (target->descriptor_set == VK_NULL_HANDLE) {
        fprintf(stderr, "Failed to create preview descriptor set\n");
        DestroyRenderTarget(target);
        return 0;
    }

    target->width = width;
    target->height = height;

    return 1;
}

void DestroyRenderTarget(struct RenderTarget* target) {
    if (!vk_ctx || !target) return;

    if (target->descriptor_set != VK_NULL_HANDLE && rami && rami->imguiInitialized) {
        ImGui_ImplVulkan_RemoveTexture(target->descriptor_set);
        target->descriptor_set = VK_NULL_HANDLE;
    }

    if (target->framebuffer != VK_NULL_HANDLE) {
        vkDestroyFramebuffer(vk_ctx->device, target->framebuffer, NULL);
        target->framebuffer = VK_NULL_HANDLE;
    }
    if (target->view != VK_NULL_HANDLE) {
        vkDestroyImageView(vk_ctx->device, target->view, NULL);
        target->view = VK_NULL_HANDLE;
    }
    if (target->image != VK_NULL_HANDLE) {
        vkDestroyImage(vk_ctx->device, target->image, NULL);
        target->image = VK_NULL_HANDLE;
    }
    if (target->memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, target->memory, NULL);
        target->memory = VK_NULL_HANDLE;
    }
    if (target->depth_view != VK_NULL_HANDLE) {
        vkDestroyImageView(vk_ctx->device, target->depth_view, NULL);
        target->depth_view = VK_NULL_HANDLE;
    }
    if (target->depth_image != VK_NULL_HANDLE) {
        vkDestroyImage(vk_ctx->device, target->depth_image, NULL);
        target->depth_image = VK_NULL_HANDLE;
    }
    if (target->depth_memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, target->depth_memory, NULL);
        target->depth_memory = VK_NULL_HANDLE;
    }

    target->width = 0;
    target->height = 0;
}

int RenderSceneToTarget(const float* view_matrix, const float* projection_matrix,
                        const float* camera_pos, struct RenderTarget* target) {
    if (!vk_ctx || !target || !view_matrix || !projection_matrix) return 0;
    if (target->framebuffer == VK_NULL_HANDLE) return 0;

    VkCommandBuffer command_buffer;
    VkCommandBufferAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc_info.commandPool = vk_ctx->command_pool;
    alloc_info.commandBufferCount = 1;

    if (vkAllocateCommandBuffers(vk_ctx->device, &alloc_info, &command_buffer) != VK_SUCCESS) {
        fprintf(stderr, "Failed to allocate preview command buffer\n");
        return 0;
    }

    VkCommandBufferBeginInfo begin_info = {};
    begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    if (vkBeginCommandBuffer(command_buffer, &begin_info) != VK_SUCCESS) {
        fprintf(stderr, "Failed to begin preview command buffer\n");
        vkFreeCommandBuffers(vk_ctx->device, vk_ctx->command_pool, 1, &command_buffer);
        return 0;
    }

    VkRenderPassBeginInfo render_pass_info = {};
    render_pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    render_pass_info.renderPass = vk_ctx->preview_render_pass;
    render_pass_info.framebuffer = target->framebuffer;
    render_pass_info.renderArea.offset.x = 0;
    render_pass_info.renderArea.offset.y = 0;
    render_pass_info.renderArea.extent.width = target->width;
    render_pass_info.renderArea.extent.height = target->height;

    VkClearValue clear_values[2];
    float clear_r = 0.0f;
    float clear_g = 0.0f;
    float clear_b = 0.0f;
    if (rami) {
        clear_r = rami->backgroundColor[0];
        clear_g = rami->backgroundColor[1];
        clear_b = rami->backgroundColor[2];
    }
    clear_values[0].color = {{clear_r, clear_g, clear_b, 1.0f}};
    clear_values[1].depthStencil = {1.0f, 0};
    render_pass_info.clearValueCount = 2;
    render_pass_info.pClearValues = clear_values;

    vkCmdBeginRenderPass(command_buffer, &render_pass_info, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport = {};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = (float)target->width;
    viewport.height = (float)target->height;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(command_buffer, 0, 1, &viewport);

    VkRect2D scissor = {};
    scissor.offset.x = 0;
    scissor.offset.y = 0;
    scissor.extent.width = target->width;
    scissor.extent.height = target->height;
    vkCmdSetScissor(command_buffer, 0, 1, &scissor);

    mat4 view_proj;
    Mat4Multiply(projection_matrix, view_matrix, view_proj);

    record_scene_draws(command_buffer, view_proj, camera_pos);

    vkCmdEndRenderPass(command_buffer);

    if (vkEndCommandBuffer(command_buffer) != VK_SUCCESS) {
        fprintf(stderr, "Failed to record preview command buffer\n");
        vkFreeCommandBuffers(vk_ctx->device, vk_ctx->command_pool, 1, &command_buffer);
        return 0;
    }

    VkSubmitInfo submit_info = {};
    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit_info.commandBufferCount = 1;
    submit_info.pCommandBuffers = &command_buffer;

    if (vkQueueSubmit(vk_ctx->graphics_queue, 1, &submit_info, VK_NULL_HANDLE) != VK_SUCCESS) {
        fprintf(stderr, "Failed to submit preview command buffer\n");
        vkFreeCommandBuffers(vk_ctx->device, vk_ctx->command_pool, 1, &command_buffer);
        return 0;
    }

    vkQueueWaitIdle(vk_ctx->graphics_queue);
    vkFreeCommandBuffers(vk_ctx->device, vk_ctx->command_pool, 1, &command_buffer);

    return 1;
}

void DrawFrame() {
    if (!vk_ctx) return;

    vkWaitForFences(vk_ctx->device, 1, &vk_ctx->in_flight_fences[vk_ctx->current_frame], VK_TRUE, UINT64_MAX);

    update_lighting_ubo(vk_ctx->current_frame);
    RenderCameraPreviewTargets();

    uint32_t image_index;
    VkResult acquire_result = vkAcquireNextImageKHR(vk_ctx->device, vk_ctx->swapchain, UINT64_MAX, 
                                                     vk_ctx->image_available_semaphores[vk_ctx->current_frame], 
                                                     VK_NULL_HANDLE, &image_index);

    if (acquire_result == VK_ERROR_OUT_OF_DATE_KHR) {
        // Swapchain is out of date - need to recreate
        rami->framebufferResized = 1;
        return;
    } else if (acquire_result != VK_SUCCESS && acquire_result != VK_SUBOPTIMAL_KHR) {
        fprintf(stderr, "Failed to acquire swap chain image\n");
        return;
    }

    vkResetFences(vk_ctx->device, 1, &vk_ctx->in_flight_fences[vk_ctx->current_frame]);

    vkResetCommandBuffer(vk_ctx->command_buffers[vk_ctx->current_frame], 0);
    record_command_buffer(vk_ctx->command_buffers[vk_ctx->current_frame], image_index);

    VkSubmitInfo submit_info = {};
    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

    VkSemaphore wait_semaphores[] = {vk_ctx->image_available_semaphores[vk_ctx->current_frame]};
    VkPipelineStageFlags wait_stages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
    submit_info.waitSemaphoreCount = 1;
    submit_info.pWaitSemaphores = wait_semaphores;
    submit_info.pWaitDstStageMask = wait_stages;

    submit_info.commandBufferCount = 1;
    submit_info.pCommandBuffers = &vk_ctx->command_buffers[vk_ctx->current_frame];

    VkSemaphore signal_semaphores[] = {vk_ctx->render_finished_semaphores[vk_ctx->current_frame]};
    submit_info.signalSemaphoreCount = 1;
    submit_info.pSignalSemaphores = signal_semaphores;

    if (vkQueueSubmit(vk_ctx->graphics_queue, 1, &submit_info, vk_ctx->in_flight_fences[vk_ctx->current_frame]) != VK_SUCCESS) {
        fprintf(stderr, "Failed to submit draw command buffer\n");
        return;
    }

    VkPresentInfoKHR present_info = {};
    present_info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present_info.waitSemaphoreCount = 1;
    present_info.pWaitSemaphores = signal_semaphores;

    VkSwapchainKHR swapchains[] = {vk_ctx->swapchain};
    present_info.swapchainCount = 1;
    present_info.pSwapchains = swapchains;
    present_info.pImageIndices = &image_index;

    VkResult present_result = vkQueuePresentKHR(vk_ctx->present_queue, &present_info);

    if (present_result == VK_ERROR_OUT_OF_DATE_KHR || present_result == VK_SUBOPTIMAL_KHR) {
        // Swapchain needs to be recreated
        rami->framebufferResized = 1;
    } else if (present_result != VK_SUCCESS) {
        fprintf(stderr, "Failed to present swap chain image\n");
    }

    vk_ctx->current_frame = (vk_ctx->current_frame + 1) % MAX_FRAMES_IN_FLIGHT;
}

void RecreateSwapchain() {
    if (!vk_ctx) return;
    
    // Get new dimensions from rami
    int width = rami->windowWidth;
    int height = rami->windowHeight;
    
    // Handle minimized window
    if (width == 0 || height == 0) {
        return;
    }
    
    // Wait for device to finish any ongoing operations
    vkDeviceWaitIdle(vk_ctx->device);
    
    LOG_SYSTEM("Recreating swapchain for new size: %dx%d\n", width, height);
    
    // Cleanup old swapchain resources
    // Cleanup framebuffers
    if (vk_ctx->swapchain_framebuffers) {
        uint32_t swapchain_image_count = 0;
        vkGetSwapchainImagesKHR(vk_ctx->device, vk_ctx->swapchain, &swapchain_image_count, NULL);
        for (uint32_t i = 0; i < swapchain_image_count; i++) {
            if (vk_ctx->swapchain_framebuffers[i] != VK_NULL_HANDLE) {
                vkDestroyFramebuffer(vk_ctx->device, vk_ctx->swapchain_framebuffers[i], NULL);
            }
        }
        free(vk_ctx->swapchain_framebuffers);
        vk_ctx->swapchain_framebuffers = NULL;
    }
    
    // Cleanup depth resources
    if (vk_ctx->depth_image_view != VK_NULL_HANDLE) {
        vkDestroyImageView(vk_ctx->device, vk_ctx->depth_image_view, NULL);
        vk_ctx->depth_image_view = VK_NULL_HANDLE;
    }
    if (vk_ctx->depth_image != VK_NULL_HANDLE) {
        vkDestroyImage(vk_ctx->device, vk_ctx->depth_image, NULL);
        vk_ctx->depth_image = VK_NULL_HANDLE;
    }
    if (vk_ctx->depth_image_memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, vk_ctx->depth_image_memory, NULL);
        vk_ctx->depth_image_memory = VK_NULL_HANDLE;
    }
    
    // Cleanup image views
    if (vk_ctx->swapchain_image_views) {
        uint32_t swapchain_image_count = 0;
        vkGetSwapchainImagesKHR(vk_ctx->device, vk_ctx->swapchain, &swapchain_image_count, NULL);
        for (uint32_t i = 0; i < swapchain_image_count; i++) {
            if (vk_ctx->swapchain_image_views[i] != VK_NULL_HANDLE) {
                vkDestroyImageView(vk_ctx->device, vk_ctx->swapchain_image_views[i], NULL);
            }
        }
        free(vk_ctx->swapchain_image_views);
        vk_ctx->swapchain_image_views = NULL;
    }
    
    // Free swapchain images array (images are owned by swapchain)
    if (vk_ctx->swapchain_images) {
        free(vk_ctx->swapchain_images);
        vk_ctx->swapchain_images = NULL;
    }
    
    // Cleanup old swapchain
    VkSwapchainKHR old_swapchain = vk_ctx->swapchain;
    vk_ctx->swapchain = VK_NULL_HANDLE;
    
    // Recreate swapchain
    VkSurfaceCapabilitiesKHR capabilities;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vk_ctx->physical_device, vk_ctx->surface, &capabilities);

    uint32_t format_count;
    vkGetPhysicalDeviceSurfaceFormatsKHR(vk_ctx->physical_device, vk_ctx->surface, &format_count, NULL);
    VkSurfaceFormatKHR* formats = (VkSurfaceFormatKHR*)malloc(format_count * sizeof(VkSurfaceFormatKHR));
    vkGetPhysicalDeviceSurfaceFormatsKHR(vk_ctx->physical_device, vk_ctx->surface, &format_count, formats);

    uint32_t present_mode_count;
    vkGetPhysicalDeviceSurfacePresentModesKHR(vk_ctx->physical_device, vk_ctx->surface, &present_mode_count, NULL);
    VkPresentModeKHR* present_modes = (VkPresentModeKHR*)malloc(present_mode_count * sizeof(VkPresentModeKHR));
    vkGetPhysicalDeviceSurfacePresentModesKHR(vk_ctx->physical_device, vk_ctx->surface, &present_mode_count, present_modes);

    // Choose surface format
    VkSurfaceFormatKHR surface_format = formats[0];
    for (uint32_t i = 0; i < format_count; i++) {
        if (formats[i].format == VK_FORMAT_B8G8R8A8_SRGB && 
            formats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            surface_format = formats[i];
            break;
        }
    }

    // Choose present mode
    VkPresentModeKHR present_mode = VK_PRESENT_MODE_FIFO_KHR;
    for (uint32_t i = 0; i < present_mode_count; i++) {
        if (present_modes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
            present_mode = present_modes[i];
            break;
        }
    }

    // Choose extent
    VkExtent2D extent;
    if (capabilities.currentExtent.width != UINT32_MAX) {
        extent = capabilities.currentExtent;
    } else {
        extent.width = (uint32_t)width;
        extent.height = (uint32_t)height;
        if (extent.width < capabilities.minImageExtent.width) extent.width = capabilities.minImageExtent.width;
        if (extent.width > capabilities.maxImageExtent.width) extent.width = capabilities.maxImageExtent.width;
        if (extent.height < capabilities.minImageExtent.height) extent.height = capabilities.minImageExtent.height;
        if (extent.height > capabilities.maxImageExtent.height) extent.height = capabilities.maxImageExtent.height;
    }

    uint32_t image_count = capabilities.minImageCount + 1;
    if (capabilities.maxImageCount > 0 && image_count > capabilities.maxImageCount) {
        image_count = capabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR create_info = {};
    create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    create_info.surface = vk_ctx->surface;
    create_info.minImageCount = image_count;
    create_info.imageFormat = surface_format.format;
    create_info.imageColorSpace = surface_format.colorSpace;
    create_info.imageExtent = extent;
    create_info.imageArrayLayers = 1;
    create_info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    // Find queue families
    uint32_t queue_family_count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(vk_ctx->physical_device, &queue_family_count, NULL);
    VkQueueFamilyProperties* queue_families = (VkQueueFamilyProperties*)malloc(queue_family_count * sizeof(VkQueueFamilyProperties));
    vkGetPhysicalDeviceQueueFamilyProperties(vk_ctx->physical_device, &queue_family_count, queue_families);
    
    uint32_t graphics_family = UINT32_MAX;
    uint32_t present_family = UINT32_MAX;
    for (uint32_t i = 0; i < queue_family_count; i++) {
        if (queue_families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            graphics_family = i;
        }
        VkBool32 present_support = 0;
        vkGetPhysicalDeviceSurfaceSupportKHR(vk_ctx->physical_device, i, vk_ctx->surface, &present_support);
        if (present_support) {
            present_family = i;
        }
        if (graphics_family != UINT32_MAX && present_family != UINT32_MAX) break;
    }
    free(queue_families);

    uint32_t queue_family_indices[] = {graphics_family, present_family};

    if (graphics_family != present_family) {
        create_info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        create_info.queueFamilyIndexCount = 2;
        create_info.pQueueFamilyIndices = queue_family_indices;
    } else {
        create_info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    create_info.preTransform = capabilities.currentTransform;
    create_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    create_info.presentMode = present_mode;
    create_info.clipped = VK_TRUE;
    create_info.oldSwapchain = old_swapchain;

    if (vkCreateSwapchainKHR(vk_ctx->device, &create_info, NULL, &vk_ctx->swapchain) != VK_SUCCESS) {
        fprintf(stderr, "Failed to recreate swap chain\n");
        free(formats);
        free(present_modes);
        return;
    }

    // Destroy old swapchain after new one is created
    if (old_swapchain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(vk_ctx->device, old_swapchain, NULL);
    }

    // Get swapchain images
    vkGetSwapchainImagesKHR(vk_ctx->device, vk_ctx->swapchain, &image_count, NULL);
    vk_ctx->swapchain_images = (VkImage*)malloc(image_count * sizeof(VkImage));
    vkGetSwapchainImagesKHR(vk_ctx->device, vk_ctx->swapchain, &image_count, vk_ctx->swapchain_images);

    vk_ctx->swapchain_image_format = surface_format.format;
    vk_ctx->swapchain_extent = extent;

    free(formats);
    free(present_modes);

    // Recreate image views
    vk_ctx->swapchain_image_views = (VkImageView*)malloc(image_count * sizeof(VkImageView));
    for (uint32_t i = 0; i < image_count; i++) {
        VkImageViewCreateInfo view_info = {};
        view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        view_info.image = vk_ctx->swapchain_images[i];
        view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view_info.format = vk_ctx->swapchain_image_format;
        view_info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        view_info.subresourceRange.baseMipLevel = 0;
        view_info.subresourceRange.levelCount = 1;
        view_info.subresourceRange.baseArrayLayer = 0;
        view_info.subresourceRange.layerCount = 1;

        if (vkCreateImageView(vk_ctx->device, &view_info, NULL, &vk_ctx->swapchain_image_views[i]) != VK_SUCCESS) {
            fprintf(stderr, "Failed to recreate image views\n");
            return;
        }
    }

    // Recreate depth resources
    VkFormat depth_formats[] = {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT};
    VkFormat depth_format = VK_FORMAT_D32_SFLOAT;
    for (int i = 0; i < 3; i++) {
        VkFormatProperties props;
        vkGetPhysicalDeviceFormatProperties(vk_ctx->physical_device, depth_formats[i], &props);
        if (props.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) {
            depth_format = depth_formats[i];
            break;
        }
    }

    // Create depth image
    VkImageCreateInfo depth_image_info = {};
    depth_image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    depth_image_info.imageType = VK_IMAGE_TYPE_2D;
    depth_image_info.extent.width = vk_ctx->swapchain_extent.width;
    depth_image_info.extent.height = vk_ctx->swapchain_extent.height;
    depth_image_info.extent.depth = 1;
    depth_image_info.mipLevels = 1;
    depth_image_info.arrayLayers = 1;
    depth_image_info.format = depth_format;
    depth_image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    depth_image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depth_image_info.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    depth_image_info.samples = VK_SAMPLE_COUNT_1_BIT;
    depth_image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateImage(vk_ctx->device, &depth_image_info, NULL, &vk_ctx->depth_image) != VK_SUCCESS) {
        fprintf(stderr, "Failed to recreate depth image\n");
        return;
    }

    VkMemoryRequirements mem_requirements;
    vkGetImageMemoryRequirements(vk_ctx->device, vk_ctx->depth_image, &mem_requirements);

    VkPhysicalDeviceMemoryProperties mem_properties;
    vkGetPhysicalDeviceMemoryProperties(vk_ctx->physical_device, &mem_properties);
    uint32_t memory_type_index = UINT32_MAX;
    for (uint32_t i = 0; i < mem_properties.memoryTypeCount; i++) {
        if ((mem_requirements.memoryTypeBits & (1 << i)) && 
            (mem_properties.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) {
            memory_type_index = i;
            break;
        }
    }

    VkMemoryAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = mem_requirements.size;
    alloc_info.memoryTypeIndex = memory_type_index;

    if (vkAllocateMemory(vk_ctx->device, &alloc_info, NULL, &vk_ctx->depth_image_memory) != VK_SUCCESS) {
        fprintf(stderr, "Failed to allocate depth image memory\n");
        return;
    }

    vkBindImageMemory(vk_ctx->device, vk_ctx->depth_image, vk_ctx->depth_image_memory, 0);

    // Create depth image view
    VkImageViewCreateInfo depth_view_info = {};
    depth_view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    depth_view_info.image = vk_ctx->depth_image;
    depth_view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    depth_view_info.format = depth_format;
    depth_view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    depth_view_info.subresourceRange.baseMipLevel = 0;
    depth_view_info.subresourceRange.levelCount = 1;
    depth_view_info.subresourceRange.baseArrayLayer = 0;
    depth_view_info.subresourceRange.layerCount = 1;

    if (vkCreateImageView(vk_ctx->device, &depth_view_info, NULL, &vk_ctx->depth_image_view) != VK_SUCCESS) {
        fprintf(stderr, "Failed to recreate depth image view\n");
        return;
    }

    // Recreate framebuffers
    vk_ctx->swapchain_framebuffers = (VkFramebuffer*)malloc(image_count * sizeof(VkFramebuffer));
    for (uint32_t i = 0; i < image_count; i++) {
        VkImageView attachments[] = {
            vk_ctx->swapchain_image_views[i],
            vk_ctx->depth_image_view
        };

        VkFramebufferCreateInfo framebuffer_info = {};
        framebuffer_info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebuffer_info.renderPass = vk_ctx->render_pass;
        framebuffer_info.attachmentCount = 2;
        framebuffer_info.pAttachments = attachments;
        framebuffer_info.width = vk_ctx->swapchain_extent.width;
        framebuffer_info.height = vk_ctx->swapchain_extent.height;
        framebuffer_info.layers = 1;

        if (vkCreateFramebuffer(vk_ctx->device, &framebuffer_info, NULL, &vk_ctx->swapchain_framebuffers[i]) != VK_SUCCESS) {
            fprintf(stderr, "Failed to recreate framebuffer\n");
            return;
        }
    }

    LOG_SYSTEM("Swapchain recreated successfully: %ux%u\n", vk_ctx->swapchain_extent.width, vk_ctx->swapchain_extent.height);
}

static uint32_t find_memory_type(uint32_t type_filter, VkMemoryPropertyFlags properties) {
    VkPhysicalDeviceMemoryProperties mem_properties;
    vkGetPhysicalDeviceMemoryProperties(vk_ctx->physical_device, &mem_properties);

    for (uint32_t i = 0; i < mem_properties.memoryTypeCount; i++) {
        if ((type_filter & (1 << i)) && (mem_properties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }

    fprintf(stderr, "Failed to find suitable memory type\n");
    return UINT32_MAX;
}

void CreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer* buffer, VkDeviceMemory* buffer_memory) {
    VkBufferCreateInfo buffer_info = {};
    buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_info.size = size;
    buffer_info.usage = usage;
    buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(vk_ctx->device, &buffer_info, NULL, buffer) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create vertex buffer\n");
        return;
    }

    VkMemoryRequirements mem_requirements;
    vkGetBufferMemoryRequirements(vk_ctx->device, *buffer, &mem_requirements);

    VkMemoryAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = mem_requirements.size;
    alloc_info.memoryTypeIndex = find_memory_type(mem_requirements.memoryTypeBits, properties);

    if (vkAllocateMemory(vk_ctx->device, &alloc_info, NULL, buffer_memory) != VK_SUCCESS) {
        fprintf(stderr, "Failed to allocate vertex buffer memory\n");
        return;
    }

    vkBindBufferMemory(vk_ctx->device, *buffer, *buffer_memory, 0);
}

void CopyBuffer(VkBuffer src_buffer, VkBuffer dst_buffer, VkDeviceSize size) {
    VkCommandBufferAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc_info.commandPool = vk_ctx->command_pool;
    alloc_info.commandBufferCount = 1;

    VkCommandBuffer command_buffer;
    vkAllocateCommandBuffers(vk_ctx->device, &alloc_info, &command_buffer);

    VkCommandBufferBeginInfo begin_info = {};
    begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    vkBeginCommandBuffer(command_buffer, &begin_info);

    VkBufferCopy copy_region = {};
    copy_region.size = size;
    vkCmdCopyBuffer(command_buffer, src_buffer, dst_buffer, 1, &copy_region);

    vkEndCommandBuffer(command_buffer);

    VkSubmitInfo submit_info = {};
    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit_info.commandBufferCount = 1;
    submit_info.pCommandBuffers = &command_buffer;

    vkQueueSubmit(vk_ctx->graphics_queue, 1, &submit_info, VK_NULL_HANDLE);
    vkQueueWaitIdle(vk_ctx->graphics_queue);

    vkFreeCommandBuffers(vk_ctx->device, vk_ctx->command_pool, 1, &command_buffer);
}

static void create_vertex_buffer() {
    VkDeviceSize buffer_size = sizeof(cube_vertices);

    // Create staging buffer
    VkBuffer staging_buffer;
    VkDeviceMemory staging_buffer_memory;
    CreateBuffer(buffer_size,
                 VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 &staging_buffer, &staging_buffer_memory);

    // Copy vertex data to staging buffer
    void* data;
    vkMapMemory(vk_ctx->device, staging_buffer_memory, 0, buffer_size, 0, &data);
    memcpy(data, cube_vertices, buffer_size);
    vkUnmapMemory(vk_ctx->device, staging_buffer_memory);

    // Create device-local vertex buffer
    CreateBuffer(buffer_size,
                 VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                 &vk_ctx->vertex_buffer, &vk_ctx->vertex_buffer_memory);

    // Copy from staging to device buffer
    CopyBuffer(staging_buffer, vk_ctx->vertex_buffer, buffer_size);

    // Cleanup staging buffer
    vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
    vkFreeMemory(vk_ctx->device, staging_buffer_memory, NULL);

    vk_ctx->vertex_count = sizeof(cube_vertices) / sizeof(struct Vertex);
}

static void create_index_buffer() {
    VkDeviceSize buffer_size = sizeof(cube_indices);

    // Create staging buffer
    VkBuffer staging_buffer;
    VkDeviceMemory staging_buffer_memory;
    CreateBuffer(buffer_size,
                 VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 &staging_buffer, &staging_buffer_memory);

    // Copy index data to staging buffer
    void* data;
    vkMapMemory(vk_ctx->device, staging_buffer_memory, 0, buffer_size, 0, &data);
    memcpy(data, cube_indices, buffer_size);
    vkUnmapMemory(vk_ctx->device, staging_buffer_memory);

    // Create device-local index buffer
    CreateBuffer(buffer_size,
                 VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                 &vk_ctx->index_buffer, &vk_ctx->index_buffer_memory);

    // Copy from staging to device buffer
    CopyBuffer(staging_buffer, vk_ctx->index_buffer, buffer_size);

    // Cleanup staging buffer
    vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
    vkFreeMemory(vk_ctx->device, staging_buffer_memory, NULL);

    vk_ctx->index_count = sizeof(cube_indices) / sizeof(uint32_t);
}

// ============================================================================
// Vulkan Context Access
// ============================================================================

struct VulkanContext* GetVulkanContext(void) {
    return vk_ctx;
}

// ============================================================================
// Environment IBL Management
// ============================================================================

int SetEnvironmentPrefilteredFromDirectory(const char* dir_path) {
    if (!vk_ctx) return 0;
    if (!dir_path || !dir_path[0]) {
        fprintf(stderr, "Invalid environment directory\n");
        return 0;
    }

    struct CubemapTexture new_prefiltered;
    struct CubemapTexture new_irradiance;
    struct Texture new_brdf_lut;
    memset(&new_prefiltered, 0, sizeof(new_prefiltered));
    memset(&new_irradiance, 0, sizeof(new_irradiance));
    memset(&new_brdf_lut, 0, sizeof(new_brdf_lut));

    if (!load_ibl_from_ktx2(dir_path, &new_prefiltered, &new_irradiance, &new_brdf_lut)) {
        if (!load_prefiltered_env_from_directory(dir_path, &new_prefiltered)) {
            return 0;
        }
        create_prefiltered_env_cubemap(&new_irradiance, DEFAULT_IRRADIANCE_CUBEMAP_SIZE);
        {
            unsigned char brdf_pixel[4] = {255, 255, 255, 255};
            create_solid_texture(&new_brdf_lut, brdf_pixel,
                                 VK_FORMAT_R8G8B8A8_UNORM, "default BRDF LUT texture");
        }
    }

    destroy_cubemap(&vk_ctx->env_prefiltered_cubemap);
    destroy_cubemap(&vk_ctx->env_irradiance_cubemap);
    destroy_texture_resource(&vk_ctx->brdf_lut_texture);
    vk_ctx->env_prefiltered_cubemap = new_prefiltered;
    vk_ctx->env_irradiance_cubemap = new_irradiance;
    vk_ctx->brdf_lut_texture = new_brdf_lut;
    update_ibl_descriptor_set();
    return 1;
}

void ResetEnvironmentPrefiltered(void) {
    if (!vk_ctx) return;
    destroy_cubemap(&vk_ctx->env_prefiltered_cubemap);
    destroy_cubemap(&vk_ctx->env_irradiance_cubemap);
    destroy_texture_resource(&vk_ctx->brdf_lut_texture);
    create_default_ibl_resources();
    update_ibl_descriptor_set();
}

// ============================================================================
// Mesh Management
// ============================================================================

int32_t CreateMesh(const struct Vertex* vertices, uint32_t vertex_count, const uint32_t* indices, uint32_t index_count, int32_t material_index) {
    if (!vk_ctx || vk_ctx->mesh_count >= MAX_MESHES) {
        fprintf(stderr, "Cannot create mesh: max meshes reached or context invalid\n");
        return -1;
    }

    int32_t mesh_index = (int32_t)vk_ctx->mesh_count;
    struct Mesh* mesh = &vk_ctx->meshes[mesh_index];
    
    // Create vertex buffer
    VkDeviceSize vertex_buffer_size = sizeof(struct Vertex) * vertex_count;
    VkBuffer staging_buffer;
    VkDeviceMemory staging_memory;
    
    CreateBuffer(vertex_buffer_size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 &staging_buffer, &staging_memory);
    
    void* data;
    vkMapMemory(vk_ctx->device, staging_memory, 0, vertex_buffer_size, 0, &data);
    memcpy(data, vertices, vertex_buffer_size);
    vkUnmapMemory(vk_ctx->device, staging_memory);
    
    CreateBuffer(vertex_buffer_size, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                 &mesh->vertex_buffer, &mesh->vertex_buffer_memory);
    
    CopyBuffer(staging_buffer, mesh->vertex_buffer, vertex_buffer_size);
    
    vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
    vkFreeMemory(vk_ctx->device, staging_memory, NULL);
    
    // Create index buffer
    VkDeviceSize index_buffer_size = sizeof(uint32_t) * index_count;
    
    CreateBuffer(index_buffer_size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 &staging_buffer, &staging_memory);
    
    vkMapMemory(vk_ctx->device, staging_memory, 0, index_buffer_size, 0, &data);
    memcpy(data, indices, index_buffer_size);
    vkUnmapMemory(vk_ctx->device, staging_memory);
    
    CreateBuffer(index_buffer_size, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                 &mesh->index_buffer, &mesh->index_buffer_memory);
    
    CopyBuffer(staging_buffer, mesh->index_buffer, index_buffer_size);
    
    vkDestroyBuffer(vk_ctx->device, staging_buffer, NULL);
    vkFreeMemory(vk_ctx->device, staging_memory, NULL);
    
    mesh->vertex_count = vertex_count;
    mesh->index_count = index_count;
    mesh->material_index = material_index;
    
    vk_ctx->mesh_count++;
    LOG_SYSTEM("Created mesh %d with %u vertices, %u indices\n", mesh_index, vertex_count, index_count);
    
    return mesh_index;
}

void DestroyMesh(int32_t mesh_index) {
    if (!vk_ctx || mesh_index < 0 || mesh_index >= (int32_t)vk_ctx->mesh_count) {
        return;
    }
    
    struct Mesh* mesh = &vk_ctx->meshes[mesh_index];
    
    if (mesh->vertex_buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(vk_ctx->device, mesh->vertex_buffer, NULL);
        mesh->vertex_buffer = VK_NULL_HANDLE;
    }
    if (mesh->vertex_buffer_memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, mesh->vertex_buffer_memory, NULL);
        mesh->vertex_buffer_memory = VK_NULL_HANDLE;
    }
    if (mesh->index_buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(vk_ctx->device, mesh->index_buffer, NULL);
        mesh->index_buffer = VK_NULL_HANDLE;
    }
    if (mesh->index_buffer_memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, mesh->index_buffer_memory, NULL);
        mesh->index_buffer_memory = VK_NULL_HANDLE;
    }
}

struct Mesh* GetMesh(int32_t mesh_index) {
    if (!vk_ctx || mesh_index < 0 || mesh_index >= (int32_t)vk_ctx->mesh_count) {
        return NULL;
    }
    return &vk_ctx->meshes[mesh_index];
}

// ============================================================================
// Texture Management
// ============================================================================

static void transition_image_layout(VkImage image, VkFormat format, VkImageLayout old_layout, VkImageLayout new_layout) {
    VkCommandBuffer command_buffer;
    VkCommandBufferAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc_info.commandPool = vk_ctx->command_pool;
    alloc_info.commandBufferCount = 1;
    vkAllocateCommandBuffers(vk_ctx->device, &alloc_info, &command_buffer);

    VkCommandBufferBeginInfo begin_info = {};
    begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(command_buffer, &begin_info);

    VkImageMemoryBarrier barrier = {};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = old_layout;
    barrier.newLayout = new_layout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = 1;

    VkPipelineStageFlags source_stage;
    VkPipelineStageFlags destination_stage;

    if (old_layout == VK_IMAGE_LAYOUT_UNDEFINED && new_layout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
        barrier.srcAccessMask = 0;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        source_stage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
        destination_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    } else if (old_layout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && new_layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        source_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        destination_stage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    } else {
        fprintf(stderr, "Unsupported layout transition\n");
        vkEndCommandBuffer(command_buffer);
        vkFreeCommandBuffers(vk_ctx->device, vk_ctx->command_pool, 1, &command_buffer);
        return;
    }

    vkCmdPipelineBarrier(command_buffer, source_stage, destination_stage, 0, 0, NULL, 0, NULL, 1, &barrier);

    vkEndCommandBuffer(command_buffer);

    VkSubmitInfo submit_info = {};
    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit_info.commandBufferCount = 1;
    submit_info.pCommandBuffers = &command_buffer;
    vkQueueSubmit(vk_ctx->graphics_queue, 1, &submit_info, VK_NULL_HANDLE);
    vkQueueWaitIdle(vk_ctx->graphics_queue);

    vkFreeCommandBuffers(vk_ctx->device, vk_ctx->command_pool, 1, &command_buffer);
}

static void copy_buffer_to_image(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height) {
    VkCommandBuffer command_buffer;
    VkCommandBufferAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc_info.commandPool = vk_ctx->command_pool;
    alloc_info.commandBufferCount = 1;
    vkAllocateCommandBuffers(vk_ctx->device, &alloc_info, &command_buffer);

    VkCommandBufferBeginInfo begin_info = {};
    begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(command_buffer, &begin_info);

    VkBufferImageCopy region = {};
    region.bufferOffset = 0;
    region.bufferRowLength = 0;
    region.bufferImageHeight = 0;
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.mipLevel = 0;
    region.imageSubresource.baseArrayLayer = 0;
    region.imageSubresource.layerCount = 1;
    region.imageOffset = {0, 0, 0};
    region.imageExtent = {width, height, 1};

    vkCmdCopyBufferToImage(command_buffer, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    vkEndCommandBuffer(command_buffer);

    VkSubmitInfo submit_info = {};
    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit_info.commandBufferCount = 1;
    submit_info.pCommandBuffers = &command_buffer;
    vkQueueSubmit(vk_ctx->graphics_queue, 1, &submit_info, VK_NULL_HANDLE);
    vkQueueWaitIdle(vk_ctx->graphics_queue);

    vkFreeCommandBuffers(vk_ctx->device, vk_ctx->command_pool, 1, &command_buffer);
}

int32_t CreateTextureWithFormat(const unsigned char* pixels, uint32_t width, uint32_t height, uint32_t channels,
                                VkFormat format) {
    if (!vk_ctx || vk_ctx->texture_count >= MAX_TEXTURES || !pixels) {
        fprintf(stderr, "Cannot create texture: invalid parameters\n");
        return -1;
    }

    int32_t texture_index = (int32_t)vk_ctx->texture_count;
    struct Texture* texture = &vk_ctx->textures[texture_index];
    if (!create_texture_resource_from_pixels(texture, pixels, width, height, channels, format,
                                              VK_SAMPLER_ADDRESS_MODE_REPEAT)) {
        fprintf(stderr, "Failed to create texture image\n");
        return -1;
    }

    vk_ctx->texture_count++;
    LOG_SYSTEM("Created texture %d (%ux%u)\n", texture_index, width, height);
    
    return texture_index;
}

int32_t CreateTexture(const unsigned char* pixels, uint32_t width, uint32_t height, uint32_t channels) {
    return CreateTextureWithFormat(pixels, width, height, channels, VK_FORMAT_R8G8B8A8_SRGB);
}

int32_t CreateTextureFromFile(const char* filepath) {
    // This will be implemented when we integrate stb_image in the gltf_loader
    fprintf(stderr, "CreateTextureFromFile not yet implemented - use CreateTexture with pixel data\n");
    return -1;
}

void DestroyTexture(int32_t texture_index) {
    if (!vk_ctx || texture_index < 0 || texture_index >= (int32_t)vk_ctx->texture_count) {
        return;
    }
    
    struct Texture* texture = &vk_ctx->textures[texture_index];
    
    if (texture->sampler != VK_NULL_HANDLE) {
        vkDestroySampler(vk_ctx->device, texture->sampler, NULL);
        texture->sampler = VK_NULL_HANDLE;
    }
    if (texture->view != VK_NULL_HANDLE) {
        vkDestroyImageView(vk_ctx->device, texture->view, NULL);
        texture->view = VK_NULL_HANDLE;
    }
    if (texture->image != VK_NULL_HANDLE) {
        vkDestroyImage(vk_ctx->device, texture->image, NULL);
        texture->image = VK_NULL_HANDLE;
    }
    if (texture->memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, texture->memory, NULL);
        texture->memory = VK_NULL_HANDLE;
    }
}

struct Texture* GetTexture(int32_t texture_index) {
    if (!vk_ctx || texture_index < 0 || texture_index >= (int32_t)vk_ctx->texture_count) {
        return NULL;
    }
    return &vk_ctx->textures[texture_index];
}

// ============================================================================
// Material Management
// ============================================================================

int32_t CreatePBRMaterial(int32_t base_color_tex, int32_t metallic_roughness_tex, int32_t normal_tex,
                          const float* base_color_factor, float metallic, float roughness,
                          int alpha_mode, float alpha_cutoff) {
    if (!vk_ctx || vk_ctx->material_count >= MAX_MATERIALS) {
        fprintf(stderr, "Cannot create material: max materials reached\n");
        return -1;
    }

    int32_t material_index = (int32_t)vk_ctx->material_count;
    struct PBRMaterial* material = &vk_ctx->materials[material_index];
    
    material->base_color_texture_index = base_color_tex;
    material->metallic_roughness_texture_index = metallic_roughness_tex;
    material->normal_texture_index = normal_tex;
    
    if (base_color_factor) {
        material->base_color_factor[0] = base_color_factor[0];
        material->base_color_factor[1] = base_color_factor[1];
        material->base_color_factor[2] = base_color_factor[2];
        material->base_color_factor[3] = base_color_factor[3];
    } else {
        material->base_color_factor[0] = 1.0f;
        material->base_color_factor[1] = 1.0f;
        material->base_color_factor[2] = 1.0f;
        material->base_color_factor[3] = 1.0f;
    }
    
    material->metallic_factor = metallic;
    material->roughness_factor = roughness;
    material->alpha_mode = alpha_mode;
    material->alpha_cutoff = alpha_cutoff;
    material->uniform_buffer = VK_NULL_HANDLE;
    material->uniform_memory = VK_NULL_HANDLE;
    
    // Allocate descriptor set
    VkDescriptorSetAllocateInfo alloc_info = {};
    alloc_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    alloc_info.descriptorPool = vk_ctx->descriptor_pool;
    alloc_info.descriptorSetCount = 1;
    alloc_info.pSetLayouts = &vk_ctx->material_descriptor_set_layout;
    
    if (vkAllocateDescriptorSets(vk_ctx->device, &alloc_info, &material->descriptor_set) != VK_SUCCESS) {
        fprintf(stderr, "Failed to allocate descriptor set for material\n");
        return -1;
    }
    
    // Get textures (use default white/normal textures as fallback)
    struct Texture* base_tex = (base_color_tex >= 0) ? GetTexture(base_color_tex) : &vk_ctx->default_white_texture;
    struct Texture* mr_tex = (metallic_roughness_tex >= 0) ? GetTexture(metallic_roughness_tex) : &vk_ctx->default_white_texture;
    struct Texture* normal_texture = (normal_tex >= 0) ? GetTexture(normal_tex) : &vk_ctx->default_normal_texture;
    
    if (!base_tex) base_tex = &vk_ctx->default_white_texture;
    if (!mr_tex) mr_tex = &vk_ctx->default_white_texture;
    if (!normal_texture) normal_texture = &vk_ctx->default_normal_texture;
    
    // Create material UBO (2 vec4s: baseColorFactor + params)
    VkDeviceSize ubo_size = 32;
    CreateBuffer(ubo_size, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 &material->uniform_buffer, &material->uniform_memory);
    void* mapped = NULL;
    if (vkMapMemory(vk_ctx->device, material->uniform_memory, 0, ubo_size, 0, &mapped) == VK_SUCCESS) {
        float params[8] = {
            material->base_color_factor[0], material->base_color_factor[1],
            material->base_color_factor[2], material->base_color_factor[3],
            material->metallic_factor, material->roughness_factor,
            material->alpha_cutoff, (float)material->alpha_mode
        };
        memcpy(mapped, params, sizeof(params));
        vkUnmapMemory(vk_ctx->device, material->uniform_memory);
    }

    // Update descriptor set
    VkDescriptorImageInfo image_infos[3];
    image_infos[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    image_infos[0].imageView = base_tex->view;
    image_infos[0].sampler = base_tex->sampler;
    
    image_infos[1].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    image_infos[1].imageView = mr_tex->view;
    image_infos[1].sampler = mr_tex->sampler;
    
    image_infos[2].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    image_infos[2].imageView = normal_texture->view;
    image_infos[2].sampler = normal_texture->sampler;
    
    VkDescriptorBufferInfo buffer_info = {};
    buffer_info.buffer = material->uniform_buffer;
    buffer_info.offset = 0;
    buffer_info.range = ubo_size;

    VkWriteDescriptorSet descriptor_writes[4];
    for (int i = 0; i < 3; i++) {
        descriptor_writes[i] = {};
        descriptor_writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptor_writes[i].dstSet = material->descriptor_set;
        descriptor_writes[i].dstBinding = i;
        descriptor_writes[i].dstArrayElement = 0;
        descriptor_writes[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        descriptor_writes[i].descriptorCount = 1;
        descriptor_writes[i].pImageInfo = &image_infos[i];
    }

    descriptor_writes[3] = {};
    descriptor_writes[3].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    descriptor_writes[3].dstSet = material->descriptor_set;
    descriptor_writes[3].dstBinding = 3;
    descriptor_writes[3].dstArrayElement = 0;
    descriptor_writes[3].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    descriptor_writes[3].descriptorCount = 1;
    descriptor_writes[3].pBufferInfo = &buffer_info;
    
    vkUpdateDescriptorSets(vk_ctx->device, 4, descriptor_writes, 0, NULL);
    
    vk_ctx->material_count++;
    LOG_SYSTEM("Created material %d with descriptor set\n", material_index);
    
    return material_index;
}

void DestroyMaterial(int32_t material_index) {
    if (!vk_ctx || material_index < 0 || material_index >= (int32_t)vk_ctx->material_count) {
        return;
    }
    struct PBRMaterial* material = &vk_ctx->materials[material_index];
    if (material->uniform_buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(vk_ctx->device, material->uniform_buffer, NULL);
        material->uniform_buffer = VK_NULL_HANDLE;
    }
    if (material->uniform_memory != VK_NULL_HANDLE) {
        vkFreeMemory(vk_ctx->device, material->uniform_memory, NULL);
        material->uniform_memory = VK_NULL_HANDLE;
    }
    // Descriptor sets are freed when the descriptor pool is destroyed
}

struct PBRMaterial* GetMaterial(int32_t material_index) {
    if (!vk_ctx || material_index < 0 || material_index >= (int32_t)vk_ctx->material_count) {
        return NULL;
    }
    return &vk_ctx->materials[material_index];
}

// ============================================================================
// Instance Buffer Management
// ============================================================================

void BeginInstanceBatch(void) {
    if (!vk_ctx) return;
    vk_ctx->instance_count = 0;
}

void AddInstance(const mat4 model, const float* color, int32_t material_id) {
    if (!vk_ctx || vk_ctx->instance_count >= vk_ctx->instance_capacity) {
        if (vk_ctx && vk_ctx->instance_count >= vk_ctx->instance_capacity) {
            fprintf(stderr, "Instance buffer full (%u instances)\n", vk_ctx->instance_capacity);
        }
        return;
    }
    
    struct InstanceData* instance = &vk_ctx->instance_data_mapped[vk_ctx->instance_count];
    
    // Copy model matrix
    memcpy(instance->model, model, sizeof(mat4));
    
    // Copy color (or default white)
    if (color) {
        instance->color[0] = color[0];
        instance->color[1] = color[1];
        instance->color[2] = color[2];
        instance->color[3] = color[3];
    } else {
        instance->color[0] = 1.0f;
        instance->color[1] = 1.0f;
        instance->color[2] = 1.0f;
        instance->color[3] = 1.0f;
    }
    
    instance->material_id = material_id;
    instance->padding[0] = 0;
    instance->padding[1] = 0;
    instance->padding[2] = 0;
    
    vk_ctx->instance_count++;
}

void EndInstanceBatch(void) {
    if (!vk_ctx || vk_ctx->instance_count == 0) return;

    // Sort instances by mesh index (stored in InstanceData.material_id)
    qsort(vk_ctx->instance_data_mapped, vk_ctx->instance_count, sizeof(struct InstanceData),
          compare_instance_mesh_index);

    // Build draw batches for contiguous runs of the same mesh index
    g_batch_count = 0;
    uint32_t i = 0;
    while (i < vk_ctx->instance_count && g_batch_count < MAX_BATCHES) {
        int32_t mesh_index = vk_ctx->instance_data_mapped[i].material_id;
        uint32_t start = i;
        uint32_t count = 1;
        i++;
        while (i < vk_ctx->instance_count && vk_ctx->instance_data_mapped[i].material_id == mesh_index) {
            count++;
            i++;
        }

        g_batches[g_batch_count].mesh_index = mesh_index;
        g_batches[g_batch_count].instance_start = start;
        g_batches[g_batch_count].instance_count = count;
        g_batches[g_batch_count].material_index = -1;
        g_batch_count++;
    }

    if (i < vk_ctx->instance_count) {
        fprintf(stderr, "Too many instance batches (%u), some instances skipped\n", MAX_BATCHES);
    }
    
    // Copy from staging to device buffer
    VkDeviceSize copy_size = sizeof(struct InstanceData) * vk_ctx->instance_count;
    CopyBuffer(vk_ctx->instance_staging_buffer, vk_ctx->instance_buffer, copy_size);
}

uint32_t GetInstanceCount(void) {
    return vk_ctx ? vk_ctx->instance_count : 0;
}

struct InstanceData* GetInstanceData(void) {
    return vk_ctx ? vk_ctx->instance_data_mapped : NULL;
}
