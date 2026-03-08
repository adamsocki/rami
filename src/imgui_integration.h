#ifndef IMGUI_INTEGRATION_H
#define IMGUI_INTEGRATION_H

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>

// Forward declarations
struct VulkanContext;

// Editor theme identifiers
enum EditorTheme {
    Theme_MidnightStudio = 0,   // Dark with warm amber accents
    Theme_ArcticLight    = 1,   // Clean bright with cool blue accents
    Theme_EmberForge     = 2,   // Dark with warm orange/copper accents
    Theme_COUNT
};

// ImGui initialization and cleanup
int InitImGui(GLFWwindow* window, struct VulkanContext* vulkan_context);
void CleanupImGui(void);

// Per-frame ImGui functions
void BeginImGuiFrame(void);
void EndImGuiFrame(void);

// Render ImGui draw data to command buffer
void RenderImGuiDrawData(VkCommandBuffer command_buffer);

// Input capture queries
int ImGuiWantCaptureMouse(void);
int ImGuiWantCaptureKeyboard(void);

// Theme management
void SetEditorTheme(enum EditorTheme theme);
enum EditorTheme GetEditorTheme(void);
void CycleEditorTheme(void);
const char* GetEditorThemeName(enum EditorTheme theme);

// Legacy compatibility
void ToggleEditorTheme(void);
int IsLightThemeActive(void);

void SaveEditorLayout(void);
void LoadEditorLayout(void);

#endif
