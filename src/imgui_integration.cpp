#include "imgui_integration.h"
#include "vulkan.h"
#include "log.h"
#include <string.h>

#include "../external/imgui/imgui.h"
#include "../external/imgui/backends/imgui_impl_glfw.h"
#include "../external/imgui/backends/imgui_impl_vulkan.h"

// ImGui descriptor pool (separate from main descriptor pool)
static VkDescriptorPool g_imgui_descriptor_pool = VK_NULL_HANDLE;
static int gUseLightTheme = 0;
static const char* gEditorLayoutPath = "imgui_editor_layout.ini";

// Check Vulkan result helper for ImGui
static void check_vk_result(VkResult err) {
    if (err != VK_SUCCESS) {
        LOG_ERROR("[ImGui] Vulkan error: %d\n", err);
    }
}

static void ApplyEditorTheme(int useLightTheme) {
    if (useLightTheme) {
        ImGui::StyleColorsLight();
    } else {
        ImGui::StyleColorsDark();
    }

    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;

    if (useLightTheme) {
        colors[ImGuiCol_WindowBg] = ImVec4(0.94f, 0.94f, 0.95f, 1.00f);
        colors[ImGuiCol_ChildBg] = ImVec4(0.97f, 0.97f, 0.98f, 1.00f);
        colors[ImGuiCol_Header] = ImVec4(0.20f, 0.45f, 0.85f, 0.25f);
        colors[ImGuiCol_HeaderHovered] = ImVec4(0.20f, 0.45f, 0.85f, 0.45f);
        colors[ImGuiCol_HeaderActive] = ImVec4(0.20f, 0.45f, 0.85f, 0.65f);
        colors[ImGuiCol_Tab] = ImVec4(0.86f, 0.88f, 0.92f, 1.00f);
        colors[ImGuiCol_TabHovered] = ImVec4(0.20f, 0.45f, 0.85f, 0.50f);
        colors[ImGuiCol_TabActive] = ImVec4(0.20f, 0.45f, 0.85f, 0.85f);
        colors[ImGuiCol_TabUnfocused] = ImVec4(0.88f, 0.90f, 0.93f, 1.00f);
        colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.78f, 0.82f, 0.90f, 1.00f);
        colors[ImGuiCol_DockingPreview] = ImVec4(0.20f, 0.45f, 0.85f, 0.70f);
        colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.88f, 0.88f, 0.90f, 1.00f);
        colors[ImGuiCol_TitleBg] = ImVec4(0.84f, 0.86f, 0.90f, 1.00f);
        colors[ImGuiCol_TitleBgActive] = ImVec4(0.76f, 0.80f, 0.88f, 1.00f);
        colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.84f, 0.86f, 0.90f, 0.75f);
    } else {
        // Dark theme with blue accents
        colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.12f, 0.13f, 1.00f);
        colors[ImGuiCol_ChildBg] = ImVec4(0.15f, 0.15f, 0.16f, 1.00f);
        colors[ImGuiCol_Header] = ImVec4(0.26f, 0.59f, 0.98f, 0.31f);
        colors[ImGuiCol_HeaderHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.80f);
        colors[ImGuiCol_HeaderActive] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
        colors[ImGuiCol_Tab] = ImVec4(0.18f, 0.18f, 0.20f, 1.00f);
        colors[ImGuiCol_TabHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.80f);
        colors[ImGuiCol_TabActive] = ImVec4(0.24f, 0.46f, 0.85f, 1.00f);
        colors[ImGuiCol_TabUnfocused] = ImVec4(0.14f, 0.14f, 0.16f, 1.00f);
        colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.20f, 0.37f, 0.70f, 1.00f);
        colors[ImGuiCol_DockingPreview] = ImVec4(0.26f, 0.59f, 0.98f, 0.70f);
        colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
        colors[ImGuiCol_TitleBg] = ImVec4(0.10f, 0.10f, 0.11f, 1.00f);
        colors[ImGuiCol_TitleBgActive] = ImVec4(0.16f, 0.16f, 0.18f, 1.00f);
        colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.10f, 0.10f, 0.11f, 0.75f);
    }

    // Improved spacing and rounding
    style.WindowPadding = ImVec2(8.0f, 8.0f);
    style.FramePadding = ImVec2(5.0f, 3.0f);
    style.ItemSpacing = ImVec2(8.0f, 4.0f);
    style.ItemInnerSpacing = ImVec2(4.0f, 4.0f);
    style.IndentSpacing = 20.0f;
    style.ScrollbarSize = 14.0f;
    style.WindowRounding = 4.0f;
    style.ChildRounding = 4.0f;
    style.FrameRounding = 3.0f;
    style.PopupRounding = 4.0f;
    style.ScrollbarRounding = 9.0f;
    style.GrabRounding = 3.0f;
    style.TabRounding = 4.0f;
    style.WindowBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
    style.PopupBorderSize = 1.0f;
    style.TabBorderSize = 0.0f;
    style.WindowMenuButtonPosition = ImGuiDir_None;
    style.ColorButtonPosition = ImGuiDir_Right;
}

int InitImGui(GLFWwindow* window, struct VulkanContext* vulkan_context) {
    LOG_SYSTEM("[ImGui] Initializing ImGui...\n");

    // Create ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = gEditorLayoutPath;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // Setup Dear ImGui style
    ApplyEditorTheme(gUseLightTheme);
    io.ConfigDockingWithShift = 0;
    io.ConfigWindowsMoveFromTitleBarOnly = 1;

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

void ToggleEditorTheme(void) {
    gUseLightTheme = !gUseLightTheme;
    ApplyEditorTheme(gUseLightTheme);
}

int IsLightThemeActive(void) {
    return gUseLightTheme;
}

void SaveEditorLayout(void) {
    ImGuiIO& io = ImGui::GetIO();
    if (!io.IniFilename || io.IniFilename[0] == '\0') return;
    ImGui::SaveIniSettingsToDisk(io.IniFilename);
}

void LoadEditorLayout(void) {
    ImGuiIO& io = ImGui::GetIO();
    if (!io.IniFilename || io.IniFilename[0] == '\0') return;
    ImGui::LoadIniSettingsFromDisk(io.IniFilename);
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
