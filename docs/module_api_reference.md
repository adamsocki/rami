# Camera Module API Reference

## Key Headers
- `src/camera/camera_modules.h`
- `src/camera/module_profiling.h`
- `src/camera/modules/*.h`

## CameraModuleInterface
`CameraModuleInterface` defines the lifecycle and editor hooks for a module.

Fields:
- `type`: enum value from `CameraModuleType`
- `name`: module label shown in UI
- `dataSize`: size of the module data struct
- `Init`: initialize module defaults
- `Update`: per-frame update
- `Cleanup`: free resources (if any)
- `GetParameters`: return editable parameters for UI/serialization
- `SetParameter`: apply a parameter change with clamping
- `DrawEditorUI`: optional custom UI (used when no parameters provided)

## Module Data Guidelines
- Use a C-style `struct` for module data.
- Initialize all fields in `Init`.
- Avoid per-frame allocations; allocate in `Init` and free in `Cleanup`.
- Keep updates deterministic and dependent only on inputs and rig state.

## Parameter Interface
- Names must fit within `CAMERA_MODULE_PARAM_NAME_LEN`.
- `GetParameters` should populate the `ModuleParameter` array and count.
- `SetParameter` should clamp values and update module data.
- Avoid expensive work in `GetParameters`; it runs each frame for UI.

## Registration
Each module should export a registration function:

```c
static struct CameraModuleInterface g_exampleModuleInterface = {
    Module_SmoothMovement,
    "Example Module",
    sizeof(struct ExampleModule),
    ExampleModuleInit,
    ExampleModuleUpdate,
    ExampleModuleCleanup,
    ExampleModuleGetParameters,
    ExampleModuleSetParameter,
    ExampleModuleDrawEditorUI
};

extern "C" void RegisterExampleModule(void) {
    RegisterCameraModule(&g_exampleModuleInterface);
}
```

Add the new module sources to `CMakeLists.txt` and register the module in
`RegisterDefaultCameraModules` (in `src/camera/camera_modules.c`).

## Profiling
Profiling is recorded automatically in the module pipeline. The camera rig UI
reads the stats via `GetCameraModuleProfileStats`. If you add new module types,
update the suggestion table in `src/camera/module_profiling.c` for helpful tips.
