#ifndef ENDLESS_RUNNER_CARTRIDGE_H
#define ENDLESS_RUNNER_CARTRIDGE_H

#include "../core/game_manager.h"

#ifdef __cplusplus
extern "C" {
#endif

// Register the endless runner cartridge with the cartridge manager
void RegisterEndlessRunnerCartridge(struct CartridgeManager* manager);

#ifdef __cplusplus
}
#endif

#endif // ENDLESS_RUNNER_CARTRIDGE_H
