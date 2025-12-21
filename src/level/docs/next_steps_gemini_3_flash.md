Based on my analysis of your codebase, you have built a very solid foundation for a Vulkan-based game engine and level editor. You've successfully implemented a C-style ECS, a hot-swappable cartridge system, a comprehensive level editor UI, and a robust PBR rendering pipeline.

### 🚀 Current Project Status

*   **Core Engine**: Vulkan-based rendering with instancing support, a C-style component system, and a cartridge system for runtime hot-swapping.
*   **Level Editor**: A feature-rich editor with an entity list, property inspector, asset browser, undo/redo system, and debug visualizations (grid, axes, frustums).
*   **Level System**: JSON-based serialization ([`level_loader.cpp`](src/level/level_loader.cpp) and [`level_saver.cpp`](src/level/level_saver.cpp)), world graph for level transitions, and persistent entity support.
*   **Systems**: Physics (AABB, Sphere, Capsule, Triggers), Scripting (Built-in behaviors like Rotator, Oscillator, PlayerController), and a dual-camera system (Editor vs. Level).
*   **Rendering**: Advanced PBR fragment shader ([`frag.glsl`](shaders/frag.glsl)) with GGX distribution, HDR tonemapping, normal mapping, and Image-Based Lighting (IBL) via KTX2 assets.

---

### 🎯 Recommended Next Steps

#### 1. Editor Polish & Workflow
*   ~~**File Dialogs**: Implement native file dialogs for "Open Level" and "Save As" in [`editor_ui.cpp`](src/editor/editor_ui.cpp:116). Currently, these are marked as TODOs.~~ ✅ **DONE** - Native macOS Cocoa dialogs implemented via [`file_dialog_mac.mm`](src/platform/file_dialog_mac.mm) with keyboard shortcuts (Ctrl+O, Ctrl+Shift+S) and unsaved changes warnings.
*   **Prefab System**: Implement a way to save a group of entities as a "Prefab" that can be reused across levels.
*   **Asset Thumbnails**: Enhance the [`asset_browser.cpp`](src/editor/asset_browser.cpp) to show small preview icons or thumbnails for models and textures.

#### 2. Rendering Enhancements
*   ~~**Dynamic Lighting**: Move away from the hardcoded directional light in [`frag.glsl`](shaders/frag.glsl:29). Implement a Light Component and pass a list of active lights (Point, Spot, Directional) to the shader via a Uniform Buffer or Storage Buffer.~~ ✅ **DONE** - Implemented `LightComponent` + `LightSystem` with per-frame lighting UBO (set=1), GPU culling to top 16 lights, and updated fragment shader loop. Editor UI supports light properties, and JSON save/load covers light data. Added debug light gizmos toggle (wire spheres/cones) and improved culling with frustum-sphere checks.
*   ~~**Normal Mapping**: The PBR shader has a binding for normal maps but currently uses geometry normals ([`frag.glsl`](shaders/frag.glsl:86)). Implement tangent space calculation in the vertex shader and sample the normal map in the fragment shader.~~ ✅ **DONE** - Implemented tangent space calculation in vertex shader and normal map sampling in fragment shader. Added support for normal maps in `PBRMaterial` and `vulkan.cpp`.
*   **Shadow Mapping**: Implement a shadow pass to add depth and realism to your scenes, especially for the new `sci-fi-building.glb` asset.
*   ~~**Environment Mapping (IBL)**: Add Image-Based Lighting using cubemaps to provide realistic reflections and ambient lighting for PBR materials.~~ ✅ **DONE** - Added Image-Based Lighting using KTX2 cubemaps (prefiltered, irradiance) and BRDF LUT. Integrated into PBR shader and editor UI.

#### 3. Physics & Gameplay
*   **Mesh Colliders**: Since you are moving towards complex models like the sci-fi building, AABB/Sphere/Capsule colliders may not be enough. Implement a simplified mesh collider or a convex hull generator.
*   **Collision Resolution**: The [`physics_system.cpp`](src/systems/physics_system.cpp) currently detects collisions and queues events. Implement basic impulse-based resolution to prevent entities from overlapping.
*   **Lua/Python Integration**: Consider integrating a lightweight scripting language like Lua to allow for faster gameplay iteration without recompiling the C++ code.

#### 4. Content Creation
*   **Sci-Fi Level**: Use your new `sci-fi-building.glb` to build a multi-level environment. Test the [`world_graph.cpp`](src/level/world_graph.cpp) by creating transitions between different rooms or floors of the building.
*   **Player Mechanics**: Refine the `PlayerController` script in [`builtin_scripts.cpp`](src/scripts/builtin_scripts.cpp:104) to support mouse-look and more fluid movement.

---

### 🧱 Robustness & Production Readiness

#### 1. Engine Stability & Diagnostics
*   **Centralized Logging**: Add a log system with severity, categories, and on-disk ring buffer logs. Include crash markers and last-frame breadcrumbs.
*   **Assert/Ensure Layer**: Create `ASSERT`/`ENSURE` macros and a consistent error code scheme for engine systems; fail fast in debug, degrade gracefully in release.
*   **GPU/CPU Instrumentation**: Add debug markers, GPU timing queries, and a frame stats overlay to spot spikes and resource leaks.

#### 2. Asset Pipeline & Data Safety
*   **Offline Asset Build Step**: Convert glTF and textures into an internal binary format with hashed dependencies, deterministic output, and a cache to speed up iteration.
*   **Asset Registry**: Assign GUIDs, track references, and add missing-asset fallbacks to avoid hard crashes when files move or get deleted.
*   ~~**Versioned Serialization**: Add schema versions and migration paths for levels, prefabs, and materials so old content loads safely.~~ ✅ **DONE** - Level JSON format includes a `version` field, and `level_loader.cpp` parses it.

#### 3. World/Scene & ECS Robustness
*   ~~**Stable Entity IDs**: Use generation counters to prevent stale references after entity deletion.~~ ✅ **DONE** - `LEEntity` struct includes a `generation` counter, and `LEEntityHandle` uses it for validation.
*   **Hierarchy + Overrides**: Add transform parenting and prefab overrides so scene edits remain safe and traceable.
*   **Transactional Scene Edits**: Apply changes in batches (with undo records) to avoid half-applied state when tools fail.

#### 4. Runtime Scheduling & Streaming
*   **Job System**: Move asset loading, animation updates, and culling to worker threads; keep Vulkan and GLFW calls on the main thread.
*   **Async Resource Creation**: Add a staging queue with fences for GPU uploads and a fallback "loading" material to keep frames stable.

#### 5. Rendering Reliability & Scalability
*   **Render Graph**: Model passes and resource lifetimes explicitly to avoid layout hazards and ease new render features.
*   ~~**Swapchain Resilience**: Harden resize/minimize handling and recreate pipelines as needed without editor restarts.~~ ✅ **DONE** - Implemented `RecreateSwapchain()` in `vulkan.cpp` which handles window resizing and minimizes by recreating the swapchain and dependent resources.
*   **Scalability Tools**: LODs, occlusion culling, and GPU-driven instance culling for large scenes.

#### 6. Physics & Gameplay Determinism
*   **Fixed Timestep + Interpolation**: Decouple simulation from rendering to reduce jitter and improve replay stability.
*   **Query API**: Raycast, sweep, and overlap helpers for gameplay and tools.
*   **CCD + Broadphase**: Prevent tunneling for fast movers and scale to large levels.

#### 7. Animation, Audio, and Input
*   **Skeletal Animation**: Blend trees, retargeting, and animation events for gameplay logic.
*   **3D Audio**: Spatialization, reverb zones, and distance attenuation for better immersion.
*   **Input Mapping**: Action/axis mapping with remapping and device profiles.

#### 8. Tooling, Testing, and QA
*   **Headless Tests**: Load levels, run systems for N frames, and validate determinism or serialization round-trips.
*   **Performance Budgets**: Scene benchmarks with frame time targets and automated regression checks.
*   **Editor Validation**: On-save checks for missing assets, invalid component data, and orphaned references.

### 🛠️ Immediate Technical Debt
*   **Texture Loading**: [`vulkan.cpp`](src/vulkan.cpp:2680) has a TODO for `CreateTextureFromFile`. Integrating `stb_image` fully into the glTF loader would streamline asset management.
*   **Alpha Blending**: Ensure the transparent pipeline in [`vulkan.cpp`](src/vulkan.cpp:1218) is correctly sorting instances by depth to avoid transparency artifacts.
