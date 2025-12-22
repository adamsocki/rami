IBL Asset Pipeline (KTX2 + cmgen) Implementation Outline
=========================================================

Goals
-----
- High-quality, offline-generated IBL assets from HDR sources.
- Fast runtime loading with reliable formats (KTX2, BC6H/float).
- Easy swapping of environments at runtime via editor/background settings.

Overview
--------
- Source: HDR equirectangular image (e.g., assets/skyboxes/<name>/source.hdr).
- Offline tool: Filament `cmgen` generates IBL outputs.
- Outputs (KTX2):
  - prefiltered specular cubemap (mip chain for roughness)
  - diffuse irradiance cubemap
  - BRDF LUT (2D)
- Runtime: load KTX2 files into Vulkan textures and bind to the PBR shader.
- Current code loads prefiltered cubemap faces from a directory; this plan
  replaces or keeps that path as a fallback.

Proposed Asset Layout
---------------------
assets/skyboxes/<name>/
  source.hdr
  prefiltered.ktx2
  irradiance.ktx2
  brdf_lut.ktx2

External Dependencies
---------------------
- Filament `cmgen` binary (offline only).
- KTX-Software library for runtime loading (KTX2 parser + Vulkan upload helpers).

Implementable Phases
--------------------
Phase 1: Offline asset generation
- Add `tools/build_ibl.sh` to run `cmgen` and emit the three KTX2 files.
- Add `tools/validate_ibl_env.sh` to verify the expected files exist.

Phase 2: Runtime KTX2 loading helpers
- Add KTX-Software under `external/` and wire it into `CMakeLists.txt`.
- Implement KTX2 load helpers for cubemap and 2D textures with Vulkan upload.

Phase 3: Vulkan IBL resources + descriptors
- Extend `struct VulkanContext` with `env_irradiance_cubemap` and `brdf_lut_texture`.
- Expand the IBL descriptor set to 3 bindings and update descriptor pool sizing.
- Create default/fallback IBL resources and clean them up in reverse order.

Phase 4: Shader integration
- Update `shaders/frag.glsl` to sample irradiance + BRDF LUT.
- Keep `EnvBRDFApprox` only if a fallback is needed.

Phase 5: Runtime switching + editor wiring
- Replace or extend `SetEnvironmentPrefilteredFromDirectory` to load the three KTX2 files.
- Update `src/cartridges/level_editor_cartridge.cpp` to reload IBL when the background changes.
- Keep the "Enable IBL" toggle in `src/editor/editor_ui.cpp`.

Implementation Guide (Codebase)
-------------------------------
1) Offline pipeline scripts
   - Create `tools/build_ibl.sh`:
     - Inputs: HDR path + output env dir.
     - Runs `cmgen` to generate:
       - `prefiltered.ktx2`
       - `irradiance.ktx2`
       - `brdf_lut.ktx2`
   - Create `tools/validate_ibl_env.sh` to assert files exist.

2) Add KTX2 dependency
   - Vendor KTX-Software under `external/ktx` (or equivalent).
   - Update `CMakeLists.txt` to add include dirs and link the KTX library.
   - Prefer the C API (`ktx.h`, `ktxvulkan.h`) to match the C-style codebase.

3) Runtime KTX2 loader helpers
   - Add helper functions in `src/vulkan.cpp` (or new `src/ktx_loader.cpp`):
     - `load_ktx2_cubemap(const char* path, struct CubemapTexture* out)`
     - `load_ktx2_texture2d(const char* path, struct Texture* out)`
   - Use:
     - `ktxTexture_CreateFromNamedFile`
     - `ktxTexture_VkUpload`
   - On failure, log to stderr and return early.

4) Extend Vulkan IBL resources
   - Update `src/vulkan.h`:
     - Add `struct CubemapTexture env_irradiance_cubemap;`
     - Add `struct Texture brdf_lut_texture;`
   - Update `create_ibl_descriptor_set_layout` to bindings:
     - 0: prefiltered cubemap
     - 1: irradiance cubemap
     - 2: BRDF LUT (2D)
   - Update `create_ibl_descriptor_pool` and `update_ibl_descriptor_set` accordingly.
   - Update `create_default_ibl_resources` and cleanup paths to include the new textures.

5) Environment loading + reload
   - Replace `SetEnvironmentPrefilteredFromDirectory` with a new loader that reads:
     - `<dir>/prefiltered.ktx2`
     - `<dir>/irradiance.ktx2`
     - `<dir>/brdf_lut.ktx2`
   - Update `src/cartridges/level_editor_cartridge.cpp` to call the new API and reset to defaults on failure.
   - Keep the old prefiltered-face loader only if you want backward compatibility.

6) Shader changes
   - Update `shaders/frag.glsl`:
     - Add `irradianceMap` + `brdfLUT` bindings in set 2.
     - Diffuse IBL: `irradiance * albedo`.
     - Specular IBL: `prefiltered * BRDF_LUT`.
   - Rebuild shaders via `./build_mac.sh`.

Validation
----------
- Run `tools/validate_ibl_env.sh` for each env directory.
- Toggle "Enable IBL" in the editor and confirm the diffuse/specular response.
- Swap `skybox_path` values and confirm IBL textures reload without leaks.
