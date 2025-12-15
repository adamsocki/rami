#ifndef ASSET_BROWSER_H
#define ASSET_BROWSER_H

#include "../level/level_data.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_ASSETS 512
#define ASSET_NAME_LEN 128
#define ASSET_PATH_LEN 256

// Asset types
enum AssetType {
    AssetType_Model,
    AssetType_Texture,
    AssetType_Audio,
    AssetType_Level,
    AssetType_Unknown
};

// Asset entry
struct AssetEntry {
    char name[ASSET_NAME_LEN];           // Filename without path
    char path[ASSET_PATH_LEN];           // Relative path from assets/
    char full_path[ASSET_PATH_LEN];      // Full filesystem path
    enum AssetType type;
    int valid;
};

// Asset browser state
struct AssetBrowserState {
    // Asset registry
    struct AssetEntry assets[MAX_ASSETS];
    int asset_count;
    
    // Current directory being viewed
    char current_directory[ASSET_PATH_LEN];
    
    // Filtering
    enum AssetType filter_type;
    char search_filter[64];
    
    // Selection
    int selected_index;
    
    // Placement mode
    int placement_mode;                   // Currently placing an asset?
    int placement_asset_index;            // Which asset being placed
    float placement_position[3];          // Current placement position
    
    // UI state
    int show_browser;
    int initialized;
};

// Global asset browser state
extern struct AssetBrowserState g_asset_browser;

// ============================================================================
// Asset Browser Management
// ============================================================================

void InitAssetBrowser(void);
void ClearAssetBrowser(void);

// Scan assets directory for files
void ScanAssetsDirectory(const char* base_path);

// Rescan (refresh) assets
void RefreshAssets(void);

// ============================================================================
// Asset Access
// ============================================================================

int GetAssetCount(void);
int GetAssetCountByType(enum AssetType type);
struct AssetEntry* GetAssetByIndex(int index);
struct AssetEntry* FindAssetByName(const char* name);
struct AssetEntry* FindAssetByPath(const char* path);

// Get filtered asset list (by type and search string)
int GetFilteredAssets(struct AssetEntry** out_assets, int max_assets);

// ============================================================================
// Asset Type Helpers
// ============================================================================

enum AssetType GetAssetTypeFromExtension(const char* filename);
const char* GetAssetTypeName(enum AssetType type);

// ============================================================================
// Placement Mode
// ============================================================================

// Enter placement mode with selected asset
void BeginAssetPlacement(int asset_index);

// Cancel placement mode
void CancelAssetPlacement(void);

// Confirm placement at current position
void ConfirmAssetPlacement(struct LevelData* level);

// Update placement position (called during placement mode)
void UpdatePlacementPosition(float x, float y, float z);

// Check if in placement mode
int IsInPlacementMode(void);

// ============================================================================
// UI
// ============================================================================

// Show/hide asset browser window
void ShowAssetBrowser(void);
void HideAssetBrowser(void);
void ToggleAssetBrowser(void);
int IsAssetBrowserVisible(void);

// Render asset browser UI (call from editor UI)
void RenderAssetBrowserUI(void);

// Set filter type (AssetType_Unknown = show all)
void SetAssetTypeFilter(enum AssetType type);

// Set search filter
void SetAssetSearchFilter(const char* search);

#ifdef __cplusplus
}
#endif

#endif // ASSET_BROWSER_H
