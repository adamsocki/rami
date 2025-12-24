#ifndef IMGUI_INTEGRATION_H
#define IMGUI_INTEGRATION_H

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>

// Forward declarations
struct VulkanContext;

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

void ToggleEditorTheme(void);
int IsLightThemeActive(void);
void SaveEditorLayout(void);
void LoadEditorLayout(void);

#endif
