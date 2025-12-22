# IBL KTX2 Pipeline - Implementation Plan

**Created:** 2025-12-19
**Status:** Planning
**Estimated Complexity:** High

## Overview

Implement a KTX2-based IBL asset pipeline with cmgen outputs (prefiltered, irradiance, BRDF LUT) and wire it into the Vulkan renderer and editor environment switching.

## Context

Current IBL uses a prefiltered cubemap loaded from a directory of faces (prefilter_mipX_faceY.*) and only binds a single cubemap sampler (set 2, binding 0). The fragment shader uses an EnvBRDFApprox for specular IBL, and environment switching is driven by the background component in the level editor. This plan replaces or extends the runtime path to load KTX2 assets and adds irradiance + BRDF LUT support.

## Step-by-Step Implementation

### Phase 1: Decisions and baseline audit

#### Step 1.1: Choose KTX2 formats and fallback behavior

**What:** Decide on KTX2 compression/format (BC6H vs RGBA16F) and whether to keep the legacy prefilter_mip loader as a fallback.

**Where:** docs/ibl_ktx2_pipeline.md, src/vulkan.cpp

**Why:** The format impacts GPU support, memory size, and upload paths.

**Considerations:**
- BC6H requires device support; fall back to RGBA16F if needed.
- Keep a default/fallback IBL to avoid rendering failures on missing assets.

#### Step 1.2: Verify current IBL integration points

**What:** Confirm existing IBL descriptor usage, shader bindings, and environment reload flow.

**Where:** src/vulkan.h, src/vulkan.cpp, shaders/frag.glsl, src/cartridges/level_editor_cartridge.cpp

**Why:** Ensures new bindings and resources are wired consistently.

### Phase 2: Offline pipeline scripts

#### Step 2.1: Add cmgen build script

**What:** Create tools/build_ibl.sh to run Filament cmgen and output KTX2 files.

**Where:** tools/build_ibl.sh

**Why:** Standardizes offline IBL asset generation.

#### Step 2.2: Add environment validation script

**What:** Create tools/validate_ibl_env.sh to check required files exist in assets/skyboxes/<name>.

**Where:** tools/validate_ibl_env.sh

**Why:** Prevents runtime loading errors from missing assets.

### Phase 3: KTX2 runtime loader integration

#### Step 3.1: Add KTX-Software dependency

**What:** Vendor KTX-Software under external/ and wire it into CMake.

**Where:** external/ktx, CMakeLists.txt

**Why:** Provides KTX2 parsing and Vulkan upload helpers.

#### Step 3.2: Implement KTX2 loader helpers

**What:** Add helper functions to load cubemap and 2D KTX2 textures and upload to Vulkan.

**Where:** src/vulkan.cpp (or new src/ktx_loader.cpp)

**Why:** Centralizes KTX2 loading and error handling.

**Code Example:**
```c
ktxTexture2* ktx = NULL;
KTX_error_code rc = ktxTexture_CreateFromNamedFile(
    path, KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, (ktxTexture**)&ktx);
if (rc != KTX_SUCCESS) {
    fprintf(stderr, "KTX load failed: %s\n", path);
    return 0;
}

ktxVulkanTexture vk_tex;
rc = ktxTexture_VkUpload((ktxTexture*)ktx, &vk_device_info, &vk_tex,
                         VK_IMAGE_TILING_OPTIMAL,
                         VK_IMAGE_USAGE_SAMPLED_BIT,
                         VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
```

**Considerations:**
- Ensure Vulkan device/queue info is initialized for ktxVulkanDeviceInfo.
- Clean up ktxTexture and vk resources on error paths.

### Phase 4: Vulkan IBL resources and descriptors

#### Step 4.1: Extend VulkanContext IBL resources

**What:** Add irradiance cubemap and BRDF LUT texture fields.

**Where:** src/vulkan.h, src/vulkan.cpp

**Why:** Store all IBL textures needed by the shader.

#### Step 4.2: Expand IBL descriptor set layout and updates

**What:** Update the IBL descriptor set to include 3 bindings and update pool sizing.

**Where:** src/vulkan.cpp

**Why:** Bind prefiltered, irradiance, and BRDF LUT to set 2.

#### Step 4.3: Add default/fallback IBL resources

**What:** Create fallback textures and update cleanup order.

**Where:** src/vulkan.cpp

**Why:** Prevent rendering issues when assets are missing or unloading.

### Phase 5: Shader and editor integration

#### Step 5.1: Update fragment shader IBL sampling

**What:** Sample irradiance and BRDF LUT, and update specular/diffuse IBL equations.

**Where:** shaders/frag.glsl

**Why:** Use physically-based IBL inputs instead of the BRDF approximation.

#### Step 5.2: Wire environment switching to new loader

**What:** Update background reload flow to call the new KTX2 IBL loader.

**Where:** src/cartridges/level_editor_cartridge.cpp

**Why:** Ensure runtime switching loads all IBL textures.

## Dependencies

- Filament cmgen binary.
- KTX-Software library (KTX2 + Vulkan helpers).

## Testing Strategy

- Run ./build_mac.sh to rebuild shaders and app.
- Load a known env folder and verify prefiltered + irradiance + BRDF LUT bind without errors.
- Toggle "Enable IBL" in the editor and verify reflections vary with roughness.
- Switch skybox path in the editor to confirm hot reload and cleanup.

## Success Criteria

- [ ] KTX2 files load without errors and update IBL descriptor set.
- [ ] Diffuse and specular IBL respond to roughness and view angle.
- [ ] Missing files fall back to default IBL without crashing.
- [ ] Environment switching reloads all three textures.

## Open Questions

- Which KTX2 format should be used by default (BC6H vs RGBA16F)?
- Keep legacy prefilter_mip face loader or remove it?
- Where should the cmgen binary live in the repo?

## References

- docs/ibl_ktx2_pipeline.md
