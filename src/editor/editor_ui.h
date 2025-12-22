#ifndef EDITOR_UI_H
#define EDITOR_UI_H

#include "editor_state.h"

#ifdef __cplusplus
extern "C" {
#endif

// Main editor UI render function
void RenderEditorUI(void);

// Individual panels
void RenderEditorMenuBar(void);
void RenderEntityListPanel(void);
void RenderPropertyPanel(void);
void RenderLevelSettingsPanel(void);
void RenderProjectExplorer(void);
void RenderToolbar(void);
void RenderDebugPanel(void);

// Helper dialogs
void RenderNewEntityDialog(void);
void RenderSaveConfirmDialog(void);

#ifdef __cplusplus
}
#endif

#endif // EDITOR_UI_H
