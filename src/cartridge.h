#ifndef CARTRIDGE_H
#define CARTRIDGE_H

// Maximum number of cartridges that can be registered
#define MAX_CARTRIDGES 16

// Cartridge lifecycle function pointers
typedef void (*CartridgeInitFunc)(void);
typedef void (*CartridgeUpdateFunc)(void);
typedef void (*CartridgeRenderFunc)(void);
typedef void (*CartridgeInputFunc)(void);
typedef void (*CartridgeCleanupFunc)(void);

// Represents a single cartridge (game/demo/experience)
struct Cartridge {
    const char* name;
    CartridgeInitFunc init;
    CartridgeUpdateFunc update;
    CartridgeRenderFunc render;
    CartridgeInputFunc input;
    CartridgeCleanupFunc cleanup;
    void* state;  // Cartridge-specific state data
};

// Manages cartridge registration and switching
struct CartridgeManager {
    struct Cartridge cartridges[MAX_CARTRIDGES];
    int cartridge_count;
    int current_cartridge_index;
    int pending_cartridge_index;
    int is_initialized;
};

// Cartridge manager functions
void InitializeCartridgeManager(struct CartridgeManager* manager);
void RegisterCartridge(struct CartridgeManager* manager,
                      const char* name,
                      CartridgeInitFunc init,
                      CartridgeUpdateFunc update,
                      CartridgeRenderFunc render,
                      CartridgeInputFunc input,
                      CartridgeCleanupFunc cleanup);
void RequestCartridgeSwitch(struct CartridgeManager* manager, int cartridge_index);
void ProcessCartridgeSwitch(struct CartridgeManager* manager);
struct Cartridge* GetCurrentCartridge(struct CartridgeManager* manager);
void RenderCartridgeUI(struct CartridgeManager* manager);

#endif // CARTRIDGE_H
