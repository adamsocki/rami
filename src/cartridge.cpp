#include "cartridge.h"
#include "log.h"
#include <stdio.h>
#include <string.h>

// ImGui headers for UI rendering
#include "imgui.h"

void InitializeCartridgeManager(struct CartridgeManager* manager) {
    if (!manager) {
        LOG_ERROR("InitializeCartridgeManager: manager is NULL\n");
        return;
    }

    memset(manager, 0, sizeof(struct CartridgeManager));
    manager->current_cartridge_index = -1;
    manager->pending_cartridge_index = -1;
    manager->cartridge_count = 0;
    manager->is_initialized = 1;

    LOG_SYSTEM("Cartridge manager initialized\n");
}

void RegisterCartridge(struct CartridgeManager* manager,
                      const char* name,
                      CartridgeInitFunc init,
                      CartridgeUpdateFunc update,
                      CartridgeRenderFunc render,
                      CartridgeInputFunc input,
                      CartridgeCleanupFunc cleanup) {
    if (!manager) {
        LOG_ERROR("RegisterCartridge: manager is NULL\n");
        return;
    }

    if (manager->cartridge_count >= MAX_CARTRIDGES) {
        LOG_ERROR("RegisterCartridge: maximum cartridges reached (%d)\n", MAX_CARTRIDGES);
        return;
    }

    struct Cartridge* cartridge = &manager->cartridges[manager->cartridge_count];
    cartridge->name = name;
    cartridge->init = init;
    cartridge->update = update;
    cartridge->render = render;
    cartridge->input = input;
    cartridge->cleanup = cleanup;

    LOG_SYSTEM("Registered cartridge: %s (index %d)\n", name, manager->cartridge_count);
    manager->cartridge_count++;
}

void RequestCartridgeSwitch(struct CartridgeManager* manager, int cartridge_index) {
    if (!manager) {
        LOG_ERROR("RequestCartridgeSwitch: manager is NULL\n");
        return;
    }

    if (cartridge_index < 0 || cartridge_index >= manager->cartridge_count) {
        LOG_ERROR("RequestCartridgeSwitch: invalid cartridge index %d\n", cartridge_index);
        return;
    }

    if (cartridge_index == manager->current_cartridge_index) {
        LOG_SYSTEM("RequestCartridgeSwitch: already on cartridge %d\n", cartridge_index);
        return;
    }

    LOG_SYSTEM("Requested cartridge switch to: %s (index %d)\n",
               manager->cartridges[cartridge_index].name, cartridge_index);
    manager->pending_cartridge_index = cartridge_index;
}

void ProcessCartridgeSwitch(struct CartridgeManager* manager) {
    if (!manager) {
        LOG_ERROR("ProcessCartridgeSwitch: manager is NULL\n");
        return;
    }

    // No pending switch
    if (manager->pending_cartridge_index == -1) {
        return;
    }

    // Cleanup current cartridge
    if (manager->current_cartridge_index != -1) {
        struct Cartridge* current = &manager->cartridges[manager->current_cartridge_index];
        if (current->cleanup) {
            LOG_SYSTEM("Cleaning up cartridge: %s\n", current->name);
            current->cleanup();
        }
    }

    // Switch to new cartridge
    manager->current_cartridge_index = manager->pending_cartridge_index;
    manager->pending_cartridge_index = -1;

    struct Cartridge* new_cartridge = &manager->cartridges[manager->current_cartridge_index];
    if (new_cartridge->init) {
        LOG_SYSTEM("Initializing cartridge: %s\n", new_cartridge->name);
        new_cartridge->init();
    }
}

struct Cartridge* GetCurrentCartridge(struct CartridgeManager* manager) {
    if (!manager) {
        LOG_ERROR("GetCurrentCartridge: manager is NULL\n");
        return NULL;
    }

    if (manager->current_cartridge_index == -1) {
        return NULL;
    }

    return &manager->cartridges[manager->current_cartridge_index];
}

void RenderCartridgeUI(struct CartridgeManager* manager) {
    if (!manager) {
        return;
    }

    // Create ImGui window for cartridge selection
    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(300, 100), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Cartridge Selector")) {
        // Get current cartridge name
        const char* current_name = "None";
        if (manager->current_cartridge_index >= 0 &&
            manager->current_cartridge_index < manager->cartridge_count) {
            current_name = manager->cartridges[manager->current_cartridge_index].name;
        }

        // Cartridge dropdown
        if (ImGui::BeginCombo("Active Cartridge", current_name)) {
            for (int i = 0; i < manager->cartridge_count; i++) {
                const bool is_selected = (i == manager->current_cartridge_index);
                if (ImGui::Selectable(manager->cartridges[i].name, is_selected)) {
                    RequestCartridgeSwitch(manager, i);
                }

                if (is_selected) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }
    }
    ImGui::End();
}
