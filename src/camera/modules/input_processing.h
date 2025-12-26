#ifndef INPUT_PROCESSING_MODULE_H
#define INPUT_PROCESSING_MODULE_H

#include "../camera_modules.h"

#ifdef __cplusplus
extern "C" {
#endif

void RegisterInputProcessingModule(void);
void InputProcessingModuleSetKeyboardInput(struct CameraRigComponent* rig,
                                           float moveX, float moveY, float moveZ,
                                           float lookX, float lookY, float zoom,
                                           int fastMove);

#ifdef __cplusplus
}
#endif

#endif // INPUT_PROCESSING_MODULE_H
