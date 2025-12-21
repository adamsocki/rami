# Emissive + Occlusion Material Support - Implementation Plan

**Created:** 2025-12-19
**Status:** Planning
**Estimated Complexity:** Medium

## Overview

Add glTF emissive and occlusion texture support end-to-end: loader parsing, Vulkan material bindings/UBO layout, and fragment shader usage. Remove the material name "glass" override so visor textures display correctly. Add a global emissive strength multiplier to the editor for tuning.

## Context

The renderer already supports base color, metallic-roughness, and normal textures via a per-material descriptor set and UBO. The fragment shader lacks emissive and occlusion handling. The glTF loader currently overrides materials named "glass" or "window" and ignores emissive/occlusion inputs.

## Step-by-Step Implementation

### Phase 1: Data + Loader Updates

#### Step 1.1: Extend material data to store emissive/occlusion inputs

**What:** Add emissive/occlusion texture indices and factors to `PBRMaterial` and update `CreatePBRMaterial` signature.

**Where:** `src/vulkan.h`, `src/vulkan.cpp`

**Why:** The renderer needs material state for new textures and factors to bind and upload to the GPU.

**Code Example:**
```c
struct PBRMaterial {
    int32_t occlusion_texture_index;
    int32_t emissive_texture_index;
    float emissive_factor[3];
    float occlusion_strength;
};
```

**Considerations:**
- Keep defaults sane (emissive=0, occlusion strength=1).
- Update all callers of `CreatePBRMaterial`.

#### Step 1.2: Load emissive + occlusion textures and factors from glTF

**What:** Parse emissive/occlusion textures, emissive factor and emissive strength extension, and occlusion strength. Mark emissive textures as sRGB and occlusion as linear. Remove the glass override.

**Where:** `src/gltf_loader.cpp`

**Why:** glTF material data must flow into renderer materials accurately.

**Code Example:**
```c
float emissive_strength = material->has_emissive_strength
    ? material->emissive_strength.emissive_strength
    : 1.0f;
```

**Considerations:**
- Apply emissive strength to emissive factor on load.
- Keep UV selection logic aware of emissive/occlusion if needed.

### Phase 2: Vulkan Bindings + UBO Layout

#### Step 2.1: Expand material descriptor set for occlusion/emissive

**What:** Add two combined image sampler bindings and update descriptor pool counts.

**Where:** `src/vulkan.cpp`

**Why:** Shaders need access to new textures.

**Code Example:**
```c
bindings[4].binding = 4; // occlusion
bindings[5].binding = 5; // emissive
```

**Considerations:**
- Update default descriptor set writes and per-material writes.

#### Step 2.2: Expand material UBO to include emissive/occlusion factors

**What:** Increase UBO size to 3 vec4s and write emissive + occlusion data.

**Where:** `src/vulkan.cpp`, `shaders/frag.glsl`

**Why:** Shader needs per-material emissive color and occlusion strength.

**Code Example:**
```c
float params[12] = { baseColor..., mrac..., emissiveRGB..., occlusionStrength };
```

**Considerations:**
- Keep ordering consistent with shader struct layout.

### Phase 3: Shader + Editor Integration

#### Step 3.1: Implement emissive + occlusion in fragment shader

**What:** Sample occlusion and emissive textures, apply occlusion to indirect light, and add emissive before tonemapping.

**Where:** `shaders/frag.glsl`

**Why:** Visual results should reflect glTF material inputs.

**Code Example:**
```glsl
vec3 emissive = texture(emissiveTex, fragUV).rgb * material.emissive_occlusion.rgb;
```

**Considerations:**
- Use occlusion only on ambient/IBL terms.

#### Step 3.2: Add emissive strength multiplier to editor

**What:** Add a global emissive multiplier in the light system state and UI; use `ibl_params.w` to pass it.

**Where:** `src/systems/light_system.h`, `src/systems/light_system.cpp`, `src/editor/editor_ui.cpp`, `shaders/frag.glsl`

**Why:** Provide quick tuning without editing assets.

**Code Example:**
```c
ImGui::DragFloat("Emissive Multiplier", &g_light_system.emissive_multiplier, 0.05f, 0.0f, 10.0f);
```

**Considerations:**
- Default to 1.0; keep backward-compatible UBO layout.

## Dependencies

- `glslc` for shader compilation (already used by build scripts).

## Testing Strategy

- Run `./build_mac.sh` to rebuild shaders and binaries.
- Load a glTF with emissive + occlusion (e.g., visor material) and verify the emissive texture shows and occlusion darkens indirect light.
- Toggle emissive multiplier in the editor and verify changes in real time.

## Success Criteria

- [ ] Emissive and occlusion textures are loaded and bound per material.
- [ ] Fragment shader uses emissive and occlusion correctly.
- [ ] Glass override is removed; visor uses actual textures.
- [ ] Editor exposes emissive multiplier and updates shader output.

## Open Questions

- Should emissive multiplier be global-only (current plan) or per material?

## References

- `src/gltf_loader.cpp`
- `src/vulkan.cpp`
- `shaders/frag.glsl`
- `src/systems/light_system.cpp`
