# IBL KTX2 Pipeline - Progress Tracker

**Plan:** `plans/ibl-ktx2-pipeline.md`
**Started:** 2025-12-19
**Status:** In Progress

## Quick Context for Continuation
- Added optional KTX2 runtime loading with fallback to legacy prefilter faces.
- IBL now binds prefiltered + irradiance cubemaps and a BRDF LUT texture (set 2).
- Added offline scripts for cmgen generation and KTX2 environment validation.
- KTX-Software cloned into external/ktx; tests/tools disabled in CMake.
- Updated KTX upload helpers to use ktxTexture_VkUploadEx and create views/samplers manually.
- Adjusted IBL scripts/loader to accept KTX1 outputs from cmgen.
- Added skybox directory browser in the editor level settings.

## Next Immediate Step
- Rebuild shaders/app and validate IBL switching with a real KTX2 environment folder.

## Progress

### Phase 1: Decisions and baseline audit
- [x] Step 1.1: Choose KTX2 formats and fallback behavior
- [x] Step 1.2: Verify current IBL integration points

### Phase 2: Offline pipeline scripts
- [x] Step 2.1: Add cmgen build script
- [x] Step 2.2: Add environment validation script

### Phase 3: KTX2 runtime loader integration
- [x] Step 3.1: Add KTX-Software dependency
- [x] Step 3.2: Implement KTX2 loader helpers

### Phase 4: Vulkan IBL resources and descriptors
- [x] Step 4.1: Extend VulkanContext IBL resources
- [x] Step 4.2: Expand IBL descriptor set layout and updates
- [x] Step 4.3: Add default/fallback IBL resources

### Phase 5: Shader and editor integration
- [x] Step 5.1: Update fragment shader IBL sampling
- [x] Step 5.2: Wire environment switching to new loader

## Testing
- [ ] Not run yet (build + shader compile pending).

## Session Log
- 2025-12-19: Initialized progress tracker.
- 2025-12-19: Implemented KTX2 loader integration, new IBL bindings, shader updates, and offline scripts.
- 2025-12-19: Vendored KTX-Software under external/ktx and disabled KTX tests/tools in CMake.
- 2025-12-19: Fixed KTX Vulkan upload API usage (create views/samplers manually).
- 2025-12-19: Updated build/validation scripts and loader to use cmgen KTX outputs.
- 2025-12-19: Added folder picker for skybox_path in the editor UI.
