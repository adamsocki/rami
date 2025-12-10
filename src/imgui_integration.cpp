#include "imgui_integration.h"
#include "vulkan.h"
#include "log.h"
#include <string.h>

#include "../external/imgui/imgui.h"
#include "../external/imgui/backends/imgui_impl_glfw.h"
#include "../external/imgui/backends/imgui_impl_vulkan.h"

// ImGui descriptor pool (separate from main descriptor pool)
static VkDescriptorPool g_imgui_descriptor_pool = VK_NULL_HANDLE;

// Check Vulkan result helper for ImGui
static void check_vk_result(VkResult err) {
    if (err != VK_SUCCESS) {
        LOG_ERROR("[ImGui] Vulkan error: %d\n", err);
    }
}

int InitImGui(GLFWwindow* window, struct VulkanContext* vulkan_context) {
    LOG_SYSTEM("[ImGui] Initializing ImGui...\n");

    // Create ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

    // Create descriptor pool for ImGui
    VkDescriptorPoolSize pool_sizes[] = {
        { VK_DESCRIPTOR_TYPE_SAMPLER, 1000 },
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1000 },
        { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1000 },
        { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1000 },
        { VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1000 },
        { VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER, 1000 },
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1000 },
        { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1000 },
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1000 },
        { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1000 },
        { VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1000 }
    };

    VkDescriptorPoolCreateInfo pool_info = {};
    pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    pool_info.maxSets = 1000;
    pool_info.poolSizeCount = sizeof(pool_sizes) / sizeof(pool_sizes[0]);
    pool_info.pPoolSizes = pool_sizes;

    if (vkCreateDescriptorPool(vulkan_context->device, &pool_info, NULL, &g_imgui_descriptor_pool) != VK_SUCCESS) {
        LOG_ERROR("[ImGui] Failed to create descriptor pool\n");
        return 0;
    }

    LOG_SYSTEM("[ImGui] Created descriptor pool\n");

    // Initialize GLFW backend
    ImGui_ImplGlfw_InitForVulkan(window, true);
    LOG_SYSTEM("[ImGui] Initialized GLFW backend\n");

    // Initialize Vulkan backend
    ImGui_ImplVulkan_InitInfo init_info = {};
    memset(&init_info, 0, sizeof(init_info));  // Zero-clear as required by ImGui

    init_info.ApiVersion = VK_API_VERSION_1_0;
    init_info.Instance = vulkan_context->instance;
    init_info.PhysicalDevice = vulkan_context->physical_device;
    init_info.Device = vulkan_context->device;
    init_info.QueueFamily = 0; // Assuming graphics queue family is 0
    init_info.Queue = vulkan_context->graphics_queue;
    init_info.PipelineCache = VK_NULL_HANDLE;
    init_info.DescriptorPool = g_imgui_descriptor_pool;
    init_info.MinImageCount = 2;
    init_info.ImageCount = 2;
    init_info.Allocator = NULL;
    init_info.CheckVkResultFn = check_vk_result;
    init_info.UseDynamicRendering = false;

    // Set pipeline info for main viewport (new API since 2025/09/26)
    memset(&init_info.PipelineInfoMain, 0, sizeof(init_info.PipelineInfoMain));
    init_info.PipelineInfoMain.RenderPass = vulkan_context->render_pass;
    init_info.PipelineInfoMain.Subpass = 0;
    init_info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;

    if (!ImGui_ImplVulkan_Init(&init_info)) {
        LOG_ERROR("[ImGui] Failed to initialize Vulkan backend\n");
        return 0;
    }
    LOG_SYSTEM("[ImGui] Initialized Vulkan backend\n");

    LOG_SYSTEM("[ImGui] Initialization complete\n");
    return 1;
}

void CleanupImGui(void) {
    LOG_SYSTEM("[ImGui] Cleaning up ImGui...\n");

    struct VulkanContext* vulkan_context = GetVulkanContext();
    if (vulkan_context && vulkan_context->device) {
        vkDeviceWaitIdle(vulkan_context->device);
    }

    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    if (g_imgui_descriptor_pool != VK_NULL_HANDLE && vulkan_context && vulkan_context->device) {
        vkDestroyDescriptorPool(vulkan_context->device, g_imgui_descriptor_pool, NULL);
        g_imgui_descriptor_pool = VK_NULL_HANDLE;
    }

    LOG_SYSTEM("[ImGui] Cleanup complete\n");
}

void BeginImGuiFrame(void) {
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void EndImGuiFrame(void) {
    ImGui::Render();
}

void RenderImGuiDrawData(VkCommandBuffer command_buffer) {
    ImDrawData* draw_data = ImGui::GetDrawData();
    if (draw_data) {
        ImGui_ImplVulkan_RenderDrawData(draw_data, command_buffer);
    }
}

int ImGuiWantCaptureMouse(void) {
    ImGuiIO& io = ImGui::GetIO();
    return io.WantCaptureMouse ? 1 : 0;
}

int ImGuiWantCaptureKeyboard(void) {
    ImGuiIO& io = ImGui::GetIO();
    return io.WantCaptureKeyboard ? 1 : 0;
}
