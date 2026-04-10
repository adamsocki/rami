#include "asset_browser.h"
#include "editor_state.h"
#include "help_system.h"
#include "../log.h"
#include "../../external/imgui/imgui.h"
#include <string.h>
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>

// Global asset browser state
struct AssetBrowserState g_asset_browser;

// ============================================================================
// Helper Functions
// ============================================================================

static int directory_exists(const char* path) {
    if (!path || path[0] == '\0') return 0;
    
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    return S_ISDIR(st.st_mode) ? 1 : 0;
}

static int str_ends_with(const char* str, const char* suffix) {
    if (!str || !suffix) return 0;
    size_t str_len = strlen(str);
    size_t suffix_len = strlen(suffix);
    if (suffix_len > str_len) return 0;
    return strcmp(str + str_len - suffix_len, suffix) == 0;
}

static int str_contains_ignore_case(const char* str, const char* substr) {
    if (!str || !substr) return 0;
    if (strlen(substr) == 0) return 1;
    
    // Simple case-insensitive search
    size_t str_len = strlen(str);
    size_t sub_len = strlen(substr);
    
    for (size_t i = 0; i <= str_len - sub_len; i++) {
        int match = 1;
        for (size_t j = 0; j < sub_len; j++) {
            char c1 = str[i + j];
            char c2 = substr[j];
            // Convert to lowercase
            if (c1 >= 'A' && c1 <= 'Z') c1 += 32;
            if (c2 >= 'A' && c2 <= 'Z') c2 += 32;
            if (c1 != c2) {
                match = 0;
                break;
            }
        }
        if (match) return 1;
    }
    return 0;
}

// ============================================================================
// Asset Browser Management
// ============================================================================

void InitAssetBrowser(void) {
    memset(&g_asset_browser, 0, sizeof(g_asset_browser));
    g_asset_browser.filter_type = AssetType_Unknown;  // Show all
    g_asset_browser.selected_index = -1;
    g_asset_browser.placement_asset_index = -1;
    g_asset_browser.initialized = 1;
    
    // Scan default assets directory
    const char* base_path = "assets";
    if (!directory_exists(base_path)) {
        if (directory_exists("../assets")) {
            base_path = "../assets";
        } else if (directory_exists("../../assets")) {
            base_path = "../../assets";
        }
    }
    ScanAssetsDirectory(base_path);
    
    LOG_SYSTEM("AssetBrowser initialized with %d assets\n", g_asset_browser.asset_count);
}

void ClearAssetBrowser(void) {
    memset(&g_asset_browser, 0, sizeof(g_asset_browser));
}

static void scan_directory_recursive(const char* base_path, const char* relative_path) {
    char full_path[ASSET_PATH_LEN];
    if (relative_path && strlen(relative_path) > 0) {
        snprintf(full_path, sizeof(full_path), "%s/%s", base_path, relative_path);
    } else {
        snprintf(full_path, sizeof(full_path), "%s", base_path);
    }
    
    DIR* dir = opendir(full_path);
    if (!dir) return;
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        // Skip . and ..
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        // Build full path for this entry
        char entry_full_path[ASSET_PATH_LEN];
        snprintf(entry_full_path, sizeof(entry_full_path), "%s/%s", full_path, entry->d_name);
        
        // Build relative path for this entry
        char entry_relative_path[ASSET_PATH_LEN];
        if (relative_path && strlen(relative_path) > 0) {
            snprintf(entry_relative_path, sizeof(entry_relative_path), "%s/%s", relative_path, entry->d_name);
        } else {
            snprintf(entry_relative_path, sizeof(entry_relative_path), "%s", entry->d_name);
        }
        
        // Check if it's a directory
        struct stat st;
        if (stat(entry_full_path, &st) == 0) {
            if (S_ISDIR(st.st_mode)) {
                // Recurse into subdirectory
                scan_directory_recursive(base_path, entry_relative_path);
            } else if (S_ISREG(st.st_mode)) {
                // Regular file - add to assets if it's a known type
                enum AssetType type = GetAssetTypeFromExtension(entry->d_name);
                if (type != AssetType_Unknown && g_asset_browser.asset_count < MAX_ASSETS) {
                    struct AssetEntry* asset = &g_asset_browser.assets[g_asset_browser.asset_count];
                    strncpy(asset->name, entry->d_name, ASSET_NAME_LEN - 1);
                    strncpy(asset->path, entry_relative_path, ASSET_PATH_LEN - 1);
                    strncpy(asset->full_path, entry_full_path, ASSET_PATH_LEN - 1);
                    asset->type = type;
                    asset->valid = 1;
                    g_asset_browser.asset_count++;
                }
            }
        }
    }
    
    closedir(dir);
}

void ScanAssetsDirectory(const char* base_path) {
    // Clear existing assets
    g_asset_browser.asset_count = 0;
    memset(g_asset_browser.assets, 0, sizeof(g_asset_browser.assets));
    
    strncpy(g_asset_browser.current_directory, base_path, ASSET_PATH_LEN - 1);
    
    // Recursively scan directory
    scan_directory_recursive(base_path, NULL);
    
    LOG_SYSTEM("AssetBrowser: Scanned '%s', found %d assets\n", base_path, g_asset_browser.asset_count);
}

void RefreshAssets(void) {
    ScanAssetsDirectory(g_asset_browser.current_directory);
}

// ============================================================================
// Asset Access
// ============================================================================

int GetAssetCount(void) {
    return g_asset_browser.asset_count;
}

int GetAssetCountByType(enum AssetType type) {
    int count = 0;
    for (int i = 0; i < g_asset_browser.asset_count; i++) {
        if (g_asset_browser.assets[i].type == type) {
            count++;
        }
    }
    return count;
}

struct AssetEntry* GetAssetByIndex(int index) {
    if (index < 0 || index >= g_asset_browser.asset_count) {
        return NULL;
    }
    return &g_asset_browser.assets[index];
}

struct AssetEntry* FindAssetByName(const char* name) {
    for (int i = 0; i < g_asset_browser.asset_count; i++) {
        if (strcmp(g_asset_browser.assets[i].name, name) == 0) {
            return &g_asset_browser.assets[i];
        }
    }
    return NULL;
}

struct AssetEntry* FindAssetByPath(const char* path) {
    for (int i = 0; i < g_asset_browser.asset_count; i++) {
        if (strcmp(g_asset_browser.assets[i].path, path) == 0) {
            return &g_asset_browser.assets[i];
        }
    }
    return NULL;
}

int GetFilteredAssets(struct AssetEntry** out_assets, int max_assets) {
    int count = 0;
    
    for (int i = 0; i < g_asset_browser.asset_count && count < max_assets; i++) {
        struct AssetEntry* asset = &g_asset_browser.assets[i];
        
        // Filter by type
        if (g_asset_browser.filter_type != AssetType_Unknown && 
            asset->type != g_asset_browser.filter_type) {
            continue;
        }
        
        // Filter by search string
        if (strlen(g_asset_browser.search_filter) > 0 &&
            !str_contains_ignore_case(asset->name, g_asset_browser.search_filter)) {
            continue;
        }
        
        out_assets[count++] = asset;
    }
    
    return count;
}

// ============================================================================
// Asset Type Helpers
// ============================================================================

enum AssetType GetAssetTypeFromExtension(const char* filename) {
    if (!filename) return AssetType_Unknown;
    
    // Models
    if (str_ends_with(filename, ".glb") || str_ends_with(filename, ".gltf") ||
        str_ends_with(filename, ".obj") || str_ends_with(filename, ".fbx")) {
        return AssetType_Model;
    }
    
    // Textures
    if (str_ends_with(filename, ".png") || str_ends_with(filename, ".jpg") ||
        str_ends_with(filename, ".jpeg") || str_ends_with(filename, ".tga") ||
        str_ends_with(filename, ".bmp")) {
        return AssetType_Texture;
    }
    
    // Audio
    if (str_ends_with(filename, ".wav") || str_ends_with(filename, ".mp3") ||
        str_ends_with(filename, ".ogg")) {
        return AssetType_Audio;
    }
    
    // Levels
    if (str_ends_with(filename, ".json")) {
        return AssetType_Level;
    }
    
    return AssetType_Unknown;
}

const char* GetAssetTypeName(enum AssetType type) {
    switch (type) {
        case AssetType_Model: return "Model";
        case AssetType_Texture: return "Texture";
        case AssetType_Audio: return "Audio";
        case AssetType_Level: return "Level";
        default: return "Unknown";
    }
}

// ============================================================================
// Placement Mode
// ============================================================================

void BeginAssetPlacement(int asset_index) {
    if (asset_index < 0 || asset_index >= g_asset_browser.asset_count) {
        return;
    }
    
    g_asset_browser.placement_mode = 1;
    g_asset_browser.placement_asset_index = asset_index;
    g_asset_browser.placement_position[0] = 0;
    g_asset_browser.placement_position[1] = 0;
    g_asset_browser.placement_position[2] = 0;
    
    LOG_SYSTEM("AssetBrowser: Began placement of '%s'\n", 
               g_asset_browser.assets[asset_index].name);
}

void CancelAssetPlacement(void) {
    g_asset_browser.placement_mode = 0;
    g_asset_browser.placement_asset_index = -1;
}

void ConfirmAssetPlacement(struct LevelData* level) {
    if (!g_asset_browser.placement_mode || !level) {
        return;
    }
    
    struct AssetEntry* asset = GetAssetByIndex(g_asset_browser.placement_asset_index);
    if (!asset) {
        CancelAssetPlacement();
        return;
    }
    
    // Create entity based on asset type
    if (asset->type == AssetType_Model) {
        // Generate unique name
        char name[ENTITY_NAME_LEN];
        snprintf(name, sizeof(name), "%s_%d", asset->name, level->entity_table.next_id);
        
        // Create prop entity at placement position
        struct LEEntityHandle handle = CreatePropEntity(level, name, asset->path,
            g_asset_browser.placement_position[0],
            g_asset_browser.placement_position[1],
            g_asset_browser.placement_position[2]);
        
        // Select the newly created entity
        if (IsValidLEHandle(&level->entity_table, handle)) {
            SelectEntity(handle);
            MarkLevelModified(level);
        }
        
        LOG_SYSTEM("AssetBrowser: Placed '%s' at (%.1f, %.1f, %.1f)\n",
                   asset->name,
                   g_asset_browser.placement_position[0],
                   g_asset_browser.placement_position[1],
                   g_asset_browser.placement_position[2]);
    }
    
    CancelAssetPlacement();
}

void UpdatePlacementPosition(float x, float y, float z) {
    g_asset_browser.placement_position[0] = x;
    g_asset_browser.placement_position[1] = y;
    g_asset_browser.placement_position[2] = z;
}

int IsInPlacementMode(void) {
    return g_asset_browser.placement_mode;
}

// ============================================================================
// UI
// ============================================================================

void ShowAssetBrowser(void) {
    g_asset_browser.show_browser = 1;
}

void HideAssetBrowser(void) {
    g_asset_browser.show_browser = 0;
}

void ToggleAssetBrowser(void) {
    g_asset_browser.show_browser = !g_asset_browser.show_browser;
}

int IsAssetBrowserVisible(void) {
    return g_asset_browser.show_browser;
}

void RenderAssetBrowserUI(void) {
    if (!g_asset_browser.show_browser) return;

    if (ImGui::Begin("Asset Browser", (bool*)&g_asset_browser.show_browser)) {
        HelpButton("asset_browser");
        // Compact toolbar row: Refresh + Type Filter
        if (ImGui::Button("Refresh")) {
            RefreshAssets();
        }
        ImGui::SameLine();

        const char* type_names[] = { "All", "Models", "Textures", "Audio", "Levels" };
        int current_filter = (int)g_asset_browser.filter_type + 1;
        if (current_filter > 4) current_filter = 0;

        ImGui::SetNextItemWidth(100);
        if (ImGui::Combo("##TypeFilter", &current_filter, type_names, 5)) {
            if (current_filter == 0) {
                g_asset_browser.filter_type = AssetType_Unknown;
            } else {
                g_asset_browser.filter_type = (enum AssetType)(current_filter - 1);
            }
        }

        ImGui::SameLine();
        struct AssetEntry* filtered_preview[MAX_ASSETS];
        int filtered_count = GetFilteredAssets(filtered_preview, MAX_ASSETS);
        ImGui::TextDisabled("(%d)", filtered_count);

        // Search box
        ImGui::PushItemWidth(-1);
        ImGui::InputTextWithHint("##Search", "Search assets...", g_asset_browser.search_filter, 64);
        ImGui::PopItemWidth();

        ImGui::Spacing();

        // Placement mode banner (prominent when active)
        if (g_asset_browser.placement_mode) {
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.15f, 0.45f, 0.15f, 0.30f));
            ImGui::BeginChild("PlacementBanner", ImVec2(-1, 30), ImGuiChildFlags_Borders);
            ImGui::Text("Click in scene to place");
            ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
            if (ImGui::SmallButton("Cancel")) {
                CancelAssetPlacement();
            }
            ImGui::EndChild();
            ImGui::PopStyleColor();
            ImGui::Spacing();
        }

        // Asset list
        float bottom_reserve = (g_asset_browser.selected_index >= 0) ? 34.0f : 4.0f;
        ImGui::BeginChild("AssetList", ImVec2(0, -bottom_reserve), ImGuiChildFlags_Borders);

        struct AssetEntry* filtered[MAX_ASSETS];
        filtered_count = GetFilteredAssets(filtered, MAX_ASSETS);

        for (int i = 0; i < filtered_count; i++) {
            struct AssetEntry* asset = filtered[i];
            int actual_index = (int)(asset - g_asset_browser.assets);

            // Type-colored icon
            ImVec4 icon_color;
            const char* icon = "";
            switch (asset->type) {
                case AssetType_Model:   icon = "[M]"; icon_color = ImVec4(0.4f, 0.75f, 1.0f, 1.0f); break;
                case AssetType_Texture: icon = "[T]"; icon_color = ImVec4(0.4f, 1.0f, 0.5f, 1.0f);  break;
                case AssetType_Audio:   icon = "[A]"; icon_color = ImVec4(1.0f, 0.75f, 0.4f, 1.0f);  break;
                case AssetType_Level:   icon = "[L]"; icon_color = ImVec4(0.9f, 0.5f, 0.9f, 1.0f);   break;
                default:                icon = "[?]"; icon_color = ImVec4(0.6f, 0.6f, 0.6f, 1.0f);   break;
            }

            ImGui::PushStyleColor(ImGuiCol_Text, icon_color);
            ImGui::Text("%s", icon);
            ImGui::PopStyleColor();

            ImGui::SameLine();

            char label[256];
            snprintf(label, sizeof(label), "%s##%d", asset->name, actual_index);

            if (ImGui::Selectable(label, g_asset_browser.selected_index == actual_index)) {
                g_asset_browser.selected_index = actual_index;
            }

            // Double-click to place model
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
                if (asset->type == AssetType_Model) {
                    BeginAssetPlacement(actual_index);
                }
            }

            // Tooltip
            if (ImGui::IsItemHovered()) {
                ImGui::BeginTooltip();
                ImGui::TextDisabled("Path:");
                ImGui::SameLine();
                ImGui::Text("%s", asset->path);
                ImGui::TextDisabled("Type:");
                ImGui::SameLine();
                ImGui::Text("%s", GetAssetTypeName(asset->type));
                ImGui::EndTooltip();
            }
        }

        ImGui::EndChild();

        // Selected asset actions
        if (g_asset_browser.selected_index >= 0) {
            struct AssetEntry* selected = GetAssetByIndex(g_asset_browser.selected_index);
            if (selected && selected->type == AssetType_Model) {
                if (ImGui::Button("Place in Scene", ImVec2(-1, 0))) {
                    BeginAssetPlacement(g_asset_browser.selected_index);
                }
            }
        }
    }
    ImGui::End();
}

void SetAssetTypeFilter(enum AssetType type) {
    g_asset_browser.filter_type = type;
}

void SetAssetSearchFilter(const char* search) {
    if (search) {
        strncpy(g_asset_browser.search_filter, search, 63);
    } else {
        g_asset_browser.search_filter[0] = '\0';
    }
}
