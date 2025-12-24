#include "../core/game_manager.h"
#include "../cartridge.h"
#include "duck_cartridge.h"
#include "template_cartridge.h"
#include "cube_garden_cartridge.h"
#include "level_editor_cartridge.h"
#include <stdio.h>

extern "C" {

void RegisterGameCartridges(struct CartridgeManager* manager) {
    if (!manager) return;
    
    printf("Registering game cartridges from library...\n");

    // Register Level Editor cartridge first (as the default)
    RegisterCartridge(manager,
                     "Level Editor",
                     LevelEditorCartridgeInit,
                     LevelEditorCartridgeUpdate,
                     LevelEditorCartridgeRender,
                     LevelEditorCartridgeInput,
                     LevelEditorCartridgeCleanup);
    
    RegisterDuckCartridge(manager);
    RegisterTemplateCartridge(manager);
    RegisterCubeGardenCartridge(manager);
}

}
