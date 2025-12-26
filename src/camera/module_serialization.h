#ifndef MODULE_SERIALIZATION_H
#define MODULE_SERIALIZATION_H

#include "../core/component.h"
#include "../../external/cjson/cJSON.h"

#ifdef __cplusplus
extern "C" {
#endif

cJSON* SerializeCameraRigComponent(struct CameraRigComponent* rig);
int DeserializeCameraRigComponent(cJSON* json, struct CameraRigComponent* rig);

#ifdef __cplusplus
}
#endif

#endif // MODULE_SERIALIZATION_H
