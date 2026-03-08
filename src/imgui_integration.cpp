#include "imgui_integration.h"
#include "vulkan.h"
#include "log.h"
#include <string.h>

#include "../external/imgui/imgui.h"
#include "../external/imgui/backends/imgui_impl_glfw.h"
#include "../external/imgui/backends/imgui_impl_vulkan.h"

// ImGui descriptor pool (separate from main descriptor pool)
static VkDescriptorPool g_imgui_descriptor_pool = VK_NULL_HANDLE;
static enum EditorTheme gCurrentTheme = Theme_MidnightStudio;
static const char* gEditorLayoutPath = "imgui_editor_layout.ini";

// Check Vulkan result helper for ImGui
static void check_vk_result(VkResult err) {
    if (err != VK_SUCCESS) {
        LOG_ERROR("[ImGui] Vulkan error: %d\n", err);
    }
}

const char* GetEditorThemeName(enum EditorTheme theme) {
    switch (theme) {
        case Theme_MidnightStudio: return "Midnight Studio";
        case Theme_ArcticLight:    return "Arctic Light";
        case Theme_EmberForge:     return "Ember Forge";
        default:                   return "Unknown";
    }
}

// ============================================================
//  THEME 1: MIDNIGHT STUDIO
//  Deep charcoal base with warm amber/gold accents.
//  Inspired by professional DCC tools. Easy on the eyes for
//  long sessions. High contrast where it matters.
// ============================================================
static void ApplyThemeMidnightStudio(void) {
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* c = style.Colors;

    // -- Base surfaces --
    c[ImGuiCol_WindowBg]            = ImVec4(0.098f, 0.098f, 0.110f, 1.00f);
    c[ImGuiCol_ChildBg]             = ImVec4(0.118f, 0.118f, 0.133f, 1.00f);
    c[ImGuiCol_PopupBg]             = ImVec4(0.118f, 0.118f, 0.133f, 0.98f);
    c[ImGuiCol_Border]              = ImVec4(0.220f, 0.220f, 0.250f, 0.50f);
    c[ImGuiCol_BorderShadow]        = ImVec4(0.000f, 0.000f, 0.000f, 0.00f);

    // -- Title bars --
    c[ImGuiCol_TitleBg]             = ImVec4(0.075f, 0.075f, 0.086f, 1.00f);
    c[ImGuiCol_TitleBgActive]       = ImVec4(0.110f, 0.098f, 0.075f, 1.00f);
    c[ImGuiCol_TitleBgCollapsed]    = ImVec4(0.075f, 0.075f, 0.086f, 0.75f);
    c[ImGuiCol_MenuBarBg]           = ImVec4(0.110f, 0.110f, 0.122f, 1.00f);

    // -- Tabs --
    c[ImGuiCol_Tab]                 = ImVec4(0.145f, 0.140f, 0.148f, 1.00f);
    c[ImGuiCol_TabHovered]          = ImVec4(0.780f, 0.580f, 0.200f, 0.65f);
    c[ImGuiCol_TabActive]           = ImVec4(0.690f, 0.490f, 0.120f, 1.00f);
    c[ImGuiCol_TabUnfocused]        = ImVec4(0.120f, 0.118f, 0.125f, 1.00f);
    c[ImGuiCol_TabUnfocusedActive]  = ImVec4(0.400f, 0.300f, 0.100f, 1.00f);

    // -- Headers / collapsing headers --
    c[ImGuiCol_Header]              = ImVec4(0.780f, 0.580f, 0.200f, 0.22f);
    c[ImGuiCol_HeaderHovered]       = ImVec4(0.780f, 0.580f, 0.200f, 0.50f);
    c[ImGuiCol_HeaderActive]        = ImVec4(0.780f, 0.580f, 0.200f, 0.72f);

    // -- Buttons --
    c[ImGuiCol_Button]              = ImVec4(0.180f, 0.175f, 0.190f, 1.00f);
    c[ImGuiCol_ButtonHovered]       = ImVec4(0.690f, 0.490f, 0.120f, 0.85f);
    c[ImGuiCol_ButtonActive]        = ImVec4(0.850f, 0.620f, 0.150f, 1.00f);

    // -- Frame (inputs, sliders, checkboxes) --
    c[ImGuiCol_FrameBg]             = ImVec4(0.155f, 0.150f, 0.165f, 1.00f);
    c[ImGuiCol_FrameBgHovered]      = ImVec4(0.200f, 0.195f, 0.215f, 1.00f);
    c[ImGuiCol_FrameBgActive]       = ImVec4(0.250f, 0.240f, 0.260f, 1.00f);

    // -- Checkbox / slider grab --
    c[ImGuiCol_CheckMark]           = ImVec4(0.920f, 0.700f, 0.220f, 1.00f);
    c[ImGuiCol_SliderGrab]          = ImVec4(0.780f, 0.580f, 0.200f, 0.90f);
    c[ImGuiCol_SliderGrabActive]    = ImVec4(0.920f, 0.700f, 0.220f, 1.00f);

    // -- Scrollbar --
    c[ImGuiCol_ScrollbarBg]         = ImVec4(0.090f, 0.090f, 0.100f, 0.80f);
    c[ImGuiCol_ScrollbarGrab]       = ImVec4(0.280f, 0.260f, 0.240f, 1.00f);
    c[ImGuiCol_ScrollbarGrabHovered]= ImVec4(0.400f, 0.360f, 0.300f, 1.00f);
    c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.500f, 0.440f, 0.340f, 1.00f);

    // -- Separator --
    c[ImGuiCol_Separator]           = ImVec4(0.300f, 0.260f, 0.180f, 0.50f);
    c[ImGuiCol_SeparatorHovered]    = ImVec4(0.780f, 0.580f, 0.200f, 0.70f);
    c[ImGuiCol_SeparatorActive]     = ImVec4(0.920f, 0.700f, 0.220f, 1.00f);

    // -- Resize grip --
    c[ImGuiCol_ResizeGrip]          = ImVec4(0.780f, 0.580f, 0.200f, 0.15f);
    c[ImGuiCol_ResizeGripHovered]   = ImVec4(0.780f, 0.580f, 0.200f, 0.50f);
    c[ImGuiCol_ResizeGripActive]    = ImVec4(0.920f, 0.700f, 0.220f, 0.90f);

    // -- Docking --
    c[ImGuiCol_DockingPreview]      = ImVec4(0.780f, 0.580f, 0.200f, 0.60f);
    c[ImGuiCol_DockingEmptyBg]      = ImVec4(0.120f, 0.120f, 0.130f, 1.00f);

    // -- Text --
    c[ImGuiCol_Text]                = ImVec4(0.900f, 0.890f, 0.860f, 1.00f);
    c[ImGuiCol_TextDisabled]        = ImVec4(0.500f, 0.480f, 0.440f, 1.00f);
    c[ImGuiCol_TextSelectedBg]      = ImVec4(0.780f, 0.580f, 0.200f, 0.35f);

    // -- Nav --
    c[ImGuiCol_NavHighlight]        = ImVec4(0.920f, 0.700f, 0.220f, 0.80f);

    // -- Style geometry --
    style.WindowPadding     = ImVec2(10.0f, 10.0f);
    style.FramePadding      = ImVec2(8.0f, 4.0f);
    style.CellPadding       = ImVec2(4.0f, 3.0f);
    style.ItemSpacing       = ImVec2(8.0f, 5.0f);
    style.ItemInnerSpacing  = ImVec2(6.0f, 4.0f);
    style.IndentSpacing     = 18.0f;
    style.ScrollbarSize     = 12.0f;
    style.GrabMinSize       = 10.0f;

    style.WindowRounding    = 6.0f;
    style.ChildRounding     = 4.0f;
    style.FrameRounding     = 4.0f;
    style.PopupRounding     = 4.0f;
    style.ScrollbarRounding = 6.0f;
    style.GrabRounding      = 3.0f;
    style.TabRounding       = 4.0f;

    style.WindowBorderSize  = 1.0f;
    style.FrameBorderSize   = 0.0f;
    style.PopupBorderSize   = 1.0f;
    style.TabBorderSize     = 0.0f;

    style.WindowMenuButtonPosition = ImGuiDir_None;
    style.ColorButtonPosition      = ImGuiDir_Right;
}

// ============================================================
//  THEME 2: ARCTIC LIGHT
//  Bright, airy workspace with icy blue accents and crisp
//  typography contrast. Like working on a glacier.
//  Excellent readability, minimal eye strain in well-lit rooms.
// ============================================================
static void ApplyThemeArcticLight(void) {
    ImGui::StyleColorsLight();
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* c = style.Colors;

    // -- Base surfaces --
    c[ImGuiCol_WindowBg]            = ImVec4(0.955f, 0.960f, 0.970f, 1.00f);
    c[ImGuiCol_ChildBg]             = ImVec4(0.975f, 0.978f, 0.985f, 1.00f);
    c[ImGuiCol_PopupBg]             = ImVec4(0.980f, 0.982f, 0.988f, 0.98f);
    c[ImGuiCol_Border]              = ImVec4(0.750f, 0.790f, 0.850f, 0.45f);
    c[ImGuiCol_BorderShadow]        = ImVec4(0.000f, 0.000f, 0.000f, 0.00f);

    // -- Title bars --
    c[ImGuiCol_TitleBg]             = ImVec4(0.880f, 0.900f, 0.930f, 1.00f);
    c[ImGuiCol_TitleBgActive]       = ImVec4(0.820f, 0.860f, 0.920f, 1.00f);
    c[ImGuiCol_TitleBgCollapsed]    = ImVec4(0.900f, 0.915f, 0.940f, 0.75f);
    c[ImGuiCol_MenuBarBg]           = ImVec4(0.920f, 0.930f, 0.950f, 1.00f);

    // -- Tabs --
    c[ImGuiCol_Tab]                 = ImVec4(0.880f, 0.900f, 0.930f, 1.00f);
    c[ImGuiCol_TabHovered]          = ImVec4(0.300f, 0.560f, 0.850f, 0.60f);
    c[ImGuiCol_TabActive]           = ImVec4(0.300f, 0.560f, 0.850f, 1.00f);
    c[ImGuiCol_TabUnfocused]        = ImVec4(0.900f, 0.915f, 0.935f, 1.00f);
    c[ImGuiCol_TabUnfocusedActive]  = ImVec4(0.700f, 0.790f, 0.900f, 1.00f);

    // -- Headers --
    c[ImGuiCol_Header]              = ImVec4(0.300f, 0.560f, 0.850f, 0.18f);
    c[ImGuiCol_HeaderHovered]       = ImVec4(0.300f, 0.560f, 0.850f, 0.40f);
    c[ImGuiCol_HeaderActive]        = ImVec4(0.300f, 0.560f, 0.850f, 0.60f);

    // -- Buttons --
    c[ImGuiCol_Button]              = ImVec4(0.840f, 0.860f, 0.900f, 1.00f);
    c[ImGuiCol_ButtonHovered]       = ImVec4(0.300f, 0.560f, 0.850f, 0.75f);
    c[ImGuiCol_ButtonActive]        = ImVec4(0.220f, 0.480f, 0.780f, 1.00f);

    // -- Frames --
    c[ImGuiCol_FrameBg]             = ImVec4(0.910f, 0.920f, 0.940f, 1.00f);
    c[ImGuiCol_FrameBgHovered]      = ImVec4(0.860f, 0.880f, 0.920f, 1.00f);
    c[ImGuiCol_FrameBgActive]       = ImVec4(0.800f, 0.840f, 0.900f, 1.00f);

    // -- Checkbox / slider --
    c[ImGuiCol_CheckMark]           = ImVec4(0.200f, 0.480f, 0.820f, 1.00f);
    c[ImGuiCol_SliderGrab]          = ImVec4(0.300f, 0.560f, 0.850f, 0.85f);
    c[ImGuiCol_SliderGrabActive]    = ImVec4(0.200f, 0.480f, 0.820f, 1.00f);

    // -- Scrollbar --
    c[ImGuiCol_ScrollbarBg]         = ImVec4(0.940f, 0.945f, 0.955f, 0.80f);
    c[ImGuiCol_ScrollbarGrab]       = ImVec4(0.750f, 0.780f, 0.820f, 1.00f);
    c[ImGuiCol_ScrollbarGrabHovered]= ImVec4(0.650f, 0.690f, 0.750f, 1.00f);
    c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.550f, 0.590f, 0.660f, 1.00f);

    // -- Separator --
    c[ImGuiCol_Separator]           = ImVec4(0.700f, 0.750f, 0.820f, 0.40f);
    c[ImGuiCol_SeparatorHovered]    = ImVec4(0.300f, 0.560f, 0.850f, 0.60f);
    c[ImGuiCol_SeparatorActive]     = ImVec4(0.200f, 0.480f, 0.820f, 1.00f);

    // -- Resize grip --
    c[ImGuiCol_ResizeGrip]          = ImVec4(0.300f, 0.560f, 0.850f, 0.12f);
    c[ImGuiCol_ResizeGripHovered]   = ImVec4(0.300f, 0.560f, 0.850f, 0.45f);
    c[ImGuiCol_ResizeGripActive]    = ImVec4(0.200f, 0.480f, 0.820f, 0.85f);

    // -- Docking --
    c[ImGuiCol_DockingPreview]      = ImVec4(0.300f, 0.560f, 0.850f, 0.55f);
    c[ImGuiCol_DockingEmptyBg]      = ImVec4(0.920f, 0.930f, 0.945f, 1.00f);

    // -- Text --
    c[ImGuiCol_Text]                = ImVec4(0.140f, 0.155f, 0.180f, 1.00f);
    c[ImGuiCol_TextDisabled]        = ImVec4(0.500f, 0.530f, 0.580f, 1.00f);
    c[ImGuiCol_TextSelectedBg]      = ImVec4(0.300f, 0.560f, 0.850f, 0.30f);

    // -- Nav --
    c[ImGuiCol_NavHighlight]        = ImVec4(0.300f, 0.560f, 0.850f, 0.80f);

    // -- Style geometry --
    style.WindowPadding     = ImVec2(10.0f, 10.0f);
    style.FramePadding      = ImVec2(8.0f, 5.0f);
    style.CellPadding       = ImVec2(4.0f, 3.0f);
    style.ItemSpacing       = ImVec2(8.0f, 5.0f);
    style.ItemInnerSpacing  = ImVec2(6.0f, 4.0f);
    style.IndentSpacing     = 18.0f;
    style.ScrollbarSize     = 12.0f;
    style.GrabMinSize       = 10.0f;

    style.WindowRounding    = 8.0f;
    style.ChildRounding     = 5.0f;
    style.FrameRounding     = 5.0f;
    style.PopupRounding     = 6.0f;
    style.ScrollbarRounding = 8.0f;
    style.GrabRounding      = 4.0f;
    style.TabRounding       = 5.0f;

    style.WindowBorderSize  = 1.0f;
    style.FrameBorderSize   = 0.0f;
    style.PopupBorderSize   = 1.0f;
    style.TabBorderSize     = 0.0f;

    style.WindowMenuButtonPosition = ImGuiDir_None;
    style.ColorButtonPosition      = ImGuiDir_Right;
}

// ============================================================
//  THEME 3: EMBER FORGE
//  Deep volcanic dark with copper/orange/ember accents.
//  Industrial warmth. Like building worlds at a blacksmith's
//  workbench. Strong personality, high readability.
// ============================================================
static void ApplyThemeEmberForge(void) {
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* c = style.Colors;

    // -- Base surfaces (volcanic dark with slight warm tint) --
    c[ImGuiCol_WindowBg]            = ImVec4(0.110f, 0.090f, 0.085f, 1.00f);
    c[ImGuiCol_ChildBg]             = ImVec4(0.135f, 0.110f, 0.100f, 1.00f);
    c[ImGuiCol_PopupBg]             = ImVec4(0.140f, 0.115f, 0.105f, 0.98f);
    c[ImGuiCol_Border]              = ImVec4(0.300f, 0.220f, 0.170f, 0.45f);
    c[ImGuiCol_BorderShadow]        = ImVec4(0.000f, 0.000f, 0.000f, 0.00f);

    // -- Title bars --
    c[ImGuiCol_TitleBg]             = ImVec4(0.090f, 0.070f, 0.065f, 1.00f);
    c[ImGuiCol_TitleBgActive]       = ImVec4(0.160f, 0.100f, 0.070f, 1.00f);
    c[ImGuiCol_TitleBgCollapsed]    = ImVec4(0.090f, 0.070f, 0.065f, 0.75f);
    c[ImGuiCol_MenuBarBg]           = ImVec4(0.130f, 0.105f, 0.095f, 1.00f);

    // -- Tabs --
    c[ImGuiCol_Tab]                 = ImVec4(0.160f, 0.130f, 0.115f, 1.00f);
    c[ImGuiCol_TabHovered]          = ImVec4(0.850f, 0.420f, 0.120f, 0.60f);
    c[ImGuiCol_TabActive]           = ImVec4(0.800f, 0.380f, 0.080f, 1.00f);
    c[ImGuiCol_TabUnfocused]        = ImVec4(0.140f, 0.115f, 0.100f, 1.00f);
    c[ImGuiCol_TabUnfocusedActive]  = ImVec4(0.480f, 0.260f, 0.100f, 1.00f);

    // -- Headers --
    c[ImGuiCol_Header]              = ImVec4(0.850f, 0.420f, 0.120f, 0.20f);
    c[ImGuiCol_HeaderHovered]       = ImVec4(0.850f, 0.420f, 0.120f, 0.48f);
    c[ImGuiCol_HeaderActive]        = ImVec4(0.850f, 0.420f, 0.120f, 0.70f);

    // -- Buttons --
    c[ImGuiCol_Button]              = ImVec4(0.200f, 0.160f, 0.140f, 1.00f);
    c[ImGuiCol_ButtonHovered]       = ImVec4(0.800f, 0.380f, 0.080f, 0.80f);
    c[ImGuiCol_ButtonActive]        = ImVec4(0.920f, 0.480f, 0.120f, 1.00f);

    // -- Frames --
    c[ImGuiCol_FrameBg]             = ImVec4(0.175f, 0.145f, 0.130f, 1.00f);
    c[ImGuiCol_FrameBgHovered]      = ImVec4(0.220f, 0.185f, 0.165f, 1.00f);
    c[ImGuiCol_FrameBgActive]       = ImVec4(0.280f, 0.220f, 0.190f, 1.00f);

    // -- Checkbox / slider --
    c[ImGuiCol_CheckMark]           = ImVec4(0.950f, 0.520f, 0.140f, 1.00f);
    c[ImGuiCol_SliderGrab]          = ImVec4(0.850f, 0.420f, 0.120f, 0.85f);
    c[ImGuiCol_SliderGrabActive]    = ImVec4(0.950f, 0.520f, 0.140f, 1.00f);

    // -- Scrollbar --
    c[ImGuiCol_ScrollbarBg]         = ImVec4(0.100f, 0.080f, 0.075f, 0.80f);
    c[ImGuiCol_ScrollbarGrab]       = ImVec4(0.340f, 0.250f, 0.190f, 1.00f);
    c[ImGuiCol_ScrollbarGrabHovered]= ImVec4(0.450f, 0.330f, 0.240f, 1.00f);
    c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.560f, 0.400f, 0.280f, 1.00f);

    // -- Separator --
    c[ImGuiCol_Separator]           = ImVec4(0.400f, 0.260f, 0.140f, 0.45f);
    c[ImGuiCol_SeparatorHovered]    = ImVec4(0.850f, 0.420f, 0.120f, 0.65f);
    c[ImGuiCol_SeparatorActive]     = ImVec4(0.950f, 0.520f, 0.140f, 1.00f);

    // -- Resize grip --
    c[ImGuiCol_ResizeGrip]          = ImVec4(0.850f, 0.420f, 0.120f, 0.12f);
    c[ImGuiCol_ResizeGripHovered]   = ImVec4(0.850f, 0.420f, 0.120f, 0.48f);
    c[ImGuiCol_ResizeGripActive]    = ImVec4(0.950f, 0.520f, 0.140f, 0.88f);

    // -- Docking --
    c[ImGuiCol_DockingPreview]      = ImVec4(0.850f, 0.420f, 0.120f, 0.55f);
    c[ImGuiCol_DockingEmptyBg]      = ImVec4(0.130f, 0.105f, 0.095f, 1.00f);

    // -- Text --
    c[ImGuiCol_Text]                = ImVec4(0.920f, 0.880f, 0.830f, 1.00f);
    c[ImGuiCol_TextDisabled]        = ImVec4(0.540f, 0.480f, 0.420f, 1.00f);
    c[ImGuiCol_TextSelectedBg]      = ImVec4(0.850f, 0.420f, 0.120f, 0.32f);

    // -- Nav --
    c[ImGuiCol_NavHighlight]        = ImVec4(0.950f, 0.520f, 0.140f, 0.80f);

    // -- Style geometry (slightly more angular, industrial feel) --
    style.WindowPadding     = ImVec2(10.0f, 10.0f);
    style.FramePadding      = ImVec2(8.0f, 4.0f);
    style.CellPadding       = ImVec2(4.0f, 3.0f);
    style.ItemSpacing       = ImVec2(8.0f, 5.0f);
    style.ItemInnerSpacing  = ImVec2(6.0f, 4.0f);
    style.IndentSpacing     = 18.0f;
    style.ScrollbarSize     = 12.0f;
    style.GrabMinSize       = 10.0f;

    style.WindowRounding    = 3.0f;
    style.ChildRounding     = 2.0f;
    style.FrameRounding     = 2.0f;
    style.PopupRounding     = 3.0f;
    style.ScrollbarRounding = 4.0f;
    style.GrabRounding      = 2.0f;
    style.TabRounding       = 2.0f;

    style.WindowBorderSize  = 1.0f;
    style.FrameBorderSize   = 0.0f;
    style.PopupBorderSize   = 1.0f;
    style.TabBorderSize     = 0.0f;

    style.WindowMenuButtonPosition = ImGuiDir_None;
    style.ColorButtonPosition      = ImGuiDir_Right;
}

void SetEditorTheme(enum EditorTheme theme) {
    if (theme < 0 || theme >= Theme_COUNT) theme = Theme_MidnightStudio;
    gCurrentTheme = theme;

    switch (theme) {
        case Theme_MidnightStudio: ApplyThemeMidnightStudio(); break;
        case Theme_ArcticLight:    ApplyThemeArcticLight();     break;
        case Theme_EmberForge:     ApplyThemeEmberForge();      break;
        default:                   ApplyThemeMidnightStudio();  break;
    }
}

enum EditorTheme GetEditorTheme(void) {
    return gCurrentTheme;
}

void CycleEditorTheme(void) {
    int next = ((int)gCurrentTheme + 1) % Theme_COUNT;
    SetEditorTheme((enum EditorTheme)next);
}

// Legacy compatibility
void ToggleEditorTheme(void) {
    CycleEditorTheme();
}

int IsLightThemeActive(void) {
    return gCurrentTheme == Theme_ArcticLight ? 1 : 0;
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
    SetEditorTheme(Theme_MidnightStudio);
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
