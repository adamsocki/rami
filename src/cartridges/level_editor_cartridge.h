#ifndef LEVEL_EDITOR_CARTRIDGE_H
#define LEVEL_EDITOR_CARTRIDGE_H

#ifdef __cplusplus
extern "C" {
#endif

// Cartridge lifecycle functions
void LevelEditorCartridgeInit(void);
void LevelEditorCartridgeUpdate(void);
void LevelEditorCartridgeRender(void);
void LevelEditorCartridgeInput(void);
void LevelEditorCartridgeCleanup(void);

#ifdef __cplusplus
}
#endif

#endif // LEVEL_EDITOR_CARTRIDGE_H
