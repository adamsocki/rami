# Camera Module System

## Overview
The camera module system replaces the legacy camera union with a camera rig that
hosts discrete, toggleable behavior modules. Each module owns its own data and
can be enabled/disabled without changing the core camera component.

## Architecture
- Camera rigs live on an entity with `Transform`, `Camera`, and `CameraRig`.
- `CameraRigComponent` holds target/actual position and rotation plus module data.
- A module registry stores function pointers for module init/update/cleanup and
  parameter metadata.
- The camera system executes the module pipeline each frame on the active rig.

## Module Pipeline
1. Input modules update `rig->targetPosition` and `rig->targetRotation`.
2. Smoothing modules move `rig->actualPosition` and `rig->actualRotation`
   toward targets.
3. Collision/constraint modules clamp or push the actual/target values.
4. The camera transform is updated from the rig's actual values.

## Presets
Presets are defined in `CreateCameraRigEntity` and map to a bitmask of active
modules:
- Editor: input + smooth movement
- Gameplay: input + spring-damper + collision + constraints
- Cinematic: spring-damper + constraints

## Editor Workflow
1. Add a camera rig entity (Editor add menu).
2. Pick a preset or toggle modules manually.
3. Adjust module parameters in the inspector.
4. Save and reload the level to persist module settings.

## Performance Profiling
Module update timing is recorded in the pipeline and shown in the camera rig
editor UI. Each module reports:
- Last update time (ms)
- Smoothed average time (ms)
- Max time (ms)

The profiling budget is defined in `src/camera/module_profiling.c`. When a
module exceeds the budget, the UI shows a warning and a quick optimization tip.

## Migration From Legacy Cameras
- Existing `CameraComponent` entities continue to work.
- New camera rigs can be introduced incrementally without breaking old scenes.
- Prefer switching editor and gameplay cameras to rigs for modular behavior.
- Legacy camera movement functions remain for fallback and will be deprecated
  in a later cleanup.

## Troubleshooting
- No module effect: verify the camera rig entity is the active camera and
  `CameraRigComponent` is enabled.
- No input response: ensure `Input Processing` is active in the rig modules.
- Collision avoidance does nothing: check that colliders exist and are enabled.
- Performance warnings: reduce collision raycast length, disable debug draw, or
  turn off unused modules.
