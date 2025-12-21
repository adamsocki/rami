# Endless Runner Visual Design & Implementation Plan

## Art Direction: "Neon Synthwave"

A dark, atmospheric environment with vibrant emissive accents inspired by Tron, Outrun, and synthwave aesthetics. High contrast visuals that leverage the engine's PBR, IBL, and emissive material systems.

### Color Palette

| Role | Primary | Secondary | Accent |
|------|---------|-----------|--------|
| **Track/Floor** | Dark gray `#1a1a2e` | Deep purple `#16213e` | - |
| **Lane Lines** | Cyan `#00fff5` | - | - |
| **Track Edges** | Magenta `#ff00ff` | Pink `#ff6b9d` | - |
| **Player** | White `#ffffff` | Cyan `#00fff5` | Gold `#ffd700` |
| **Obstacles (danger)** | Red `#ff0040` | Orange `#ff6600` | - |
| **Obstacles (warning)** | Yellow `#ffff00` | Orange `#ff9500` | - |
| **Collectibles** | Green `#00ff88` | Cyan `#00fff5` | - |
| **Sky/Horizon** | Purple `#2d1b69` | Orange `#ff6b35` | Pink `#ff1493` |

---

## Phase 1: Core Visual Systems

### 1.1 Floor Tile Materials

**Base Floor Tile Material:**
```
Material: "floor_tile_base"
- Base Color: RGB(26, 26, 46) / #1a1a2e
- Metallic: 0.7
- Roughness: 0.4
- Emissive: RGB(0, 0, 0) - no emission on base
```

**Floor Tile with Grid Lines (requires texture):**
```
Texture: "floor_grid.png" (512x512)
- Base: Dark purple/gray background
- Grid: 1-2px cyan lines at 64px intervals
- Emissive Map: Grid lines emit, background doesn't

Material: "floor_tile_grid"
- Base Color Texture: floor_grid_basecolor.png
- Emissive Texture: floor_grid_emissive.png
- Emissive Factor: RGB(0, 1.0, 0.96) * 2.0 (bright cyan)
- Metallic: 0.8
- Roughness: 0.3
```

### 1.2 Lane Divider Materials

**Glowing Lane Line:**
```
Material: "lane_line"
- Base Color: RGB(0, 255, 245) / cyan
- Metallic: 0.0
- Roughness: 1.0
- Emissive: RGB(0, 2.0, 1.9) (HDR cyan, >1.0 for bloom)
```

### 1.3 Track Edge/Barrier Materials

**Edge Barrier (left/right walls):**
```
Material: "track_edge"
- Base Color: RGB(255, 0, 255) / magenta
- Metallic: 0.9
- Roughness: 0.2
- Emissive: RGB(2.0, 0, 2.0) (HDR magenta)
```

### 1.4 Obstacle Materials

**Obstacle Type 1 - Low Block (jump over):**
```
Material: "obstacle_low"
- Base Color: RGB(255, 102, 0) / orange
- Metallic: 0.85
- Roughness: 0.15
- Emissive: RGB(2.5, 0.8, 0) (bright orange)
```

**Obstacle Type 2 - High Block (slide under):**
```
Material: "obstacle_high"
- Base Color: RGB(255, 0, 64) / red-pink
- Metallic: 0.85
- Roughness: 0.15
- Emissive: RGB(2.5, 0, 0.5) (bright red)
```

**Obstacle Type 3 - Full Lane Block:**
```
Material: "obstacle_block"
- Base Color: RGB(255, 0, 0) / red
- Metallic: 0.9
- Roughness: 0.1
- Emissive: RGB(3.0, 0, 0) (intense red warning)
```

### 1.5 Player Material

**Player Character:**
```
Material: "player"
- Base Color: RGB(255, 255, 255) / white
- Metallic: 0.95
- Roughness: 0.1
- Emissive: RGB(0.5, 1.0, 1.0) (subtle cyan glow)
```

---

## Phase 2: Environment & Lighting

### 2.1 IBL Environment Setup

**Recommended HDRI/Cubemap Style:**
- Synthwave sunset gradient (purple sky → orange horizon)
- Low detail (abstract, not photorealistic)
- Strong horizon glow for reflections on metallic surfaces

**IBL Parameters:**
```c
ibl_intensity = 0.8f;
ibl_diffuse_scale = 0.3f;   // Subtle ambient fill
ibl_specular_scale = 1.2f;  // Strong reflections on chrome
emissive_multiplier = 1.5f; // Boost emissives for glow
```

### 2.2 Dynamic Lighting Configuration

**Primary Directional Light (pseudo-sun behind player):**
```c
struct LightComponent sun = {
    .type = Light_Directional,
    .color = {1.0f, 0.6f, 0.3f},  // Warm orange
    .intensity = 0.6f,
    .direction = {0.2f, -0.5f, -0.8f}  // Behind and above
};
```

**Ambient Light:**
```c
ambient_color = {0.1f, 0.05f, 0.15f};  // Dark purple tint
ambient_intensity = 0.15f;
```

### 2.3 Distance-Based Effects

**Track Fade (fog simulation via instance color):**
```c
// In update loop, modify instance color alpha based on Z distance
float fade_start = 50.0f;
float fade_end = 150.0f;
float distance = segment->position_z;
float alpha = 1.0f - smoothstep(fade_start, fade_end, distance);
instance->color[3] = alpha;
```

---

## Phase 3: Bloom Post-Processing

### 3.1 Implementation Overview

Bloom requires a multi-pass rendering approach:

1. **Render scene normally** → Main framebuffer
2. **Extract bright pixels** → Brightness threshold pass
3. **Blur bright pixels** → Gaussian blur (2-pass: horizontal + vertical)
4. **Composite** → Add blurred bloom to original image

### 3.2 Shader Additions Required

**New Files:**
- `shaders/bloom_threshold.frag` - Extract pixels above brightness threshold
- `shaders/bloom_blur.frag` - Gaussian blur pass
- `shaders/bloom_composite.frag` - Final compositing

**Bloom Threshold Fragment Shader:**
```glsl
#version 450

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outBright;

layout(set = 0, binding = 0) uniform sampler2D sceneColor;

uniform float threshold = 1.0;
uniform float softThreshold = 0.5;

void main() {
    vec3 color = texture(sceneColor, fragUV).rgb;

    // Calculate luminance
    float brightness = dot(color, vec3(0.2126, 0.7152, 0.0722));

    // Soft threshold
    float soft = brightness - threshold + softThreshold;
    soft = clamp(soft, 0.0, 2.0 * softThreshold);
    soft = soft * soft / (4.0 * softThreshold + 0.00001);

    float contribution = max(soft, brightness - threshold) / max(brightness, 0.00001);

    outBright = vec4(color * contribution, 1.0);
}
```

**Gaussian Blur Fragment Shader:**
```glsl
#version 450

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform sampler2D inputTex;

layout(push_constant) uniform BlurParams {
    vec2 direction;  // (1,0) for horizontal, (0,1) for vertical
    float texelSize;
} params;

// 9-tap Gaussian weights
const float weights[5] = float[](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);

void main() {
    vec2 texelSize = params.direction * params.texelSize;
    vec3 result = texture(inputTex, fragUV).rgb * weights[0];

    for (int i = 1; i < 5; ++i) {
        result += texture(inputTex, fragUV + texelSize * float(i)).rgb * weights[i];
        result += texture(inputTex, fragUV - texelSize * float(i)).rgb * weights[i];
    }

    outColor = vec4(result, 1.0);
}
```

**Bloom Composite Fragment Shader:**
```glsl
#version 450

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform sampler2D sceneColor;
layout(set = 0, binding = 1) uniform sampler2D bloomColor;

layout(push_constant) uniform BloomParams {
    float bloomIntensity;
    float bloomSaturation;
} params;

void main() {
    vec3 scene = texture(sceneColor, fragUV).rgb;
    vec3 bloom = texture(bloomColor, fragUV).rgb;

    // Adjust bloom saturation
    float bloomLum = dot(bloom, vec3(0.2126, 0.7152, 0.0722));
    bloom = mix(vec3(bloomLum), bloom, params.bloomSaturation);

    // Additive blend
    vec3 result = scene + bloom * params.bloomIntensity;

    outColor = vec4(result, 1.0);
}
```

### 3.3 Vulkan Resources Required

```c
// Additional framebuffers for bloom pipeline
struct BloomResources {
    // Brightness extraction
    VkImage bright_image;
    VkImageView bright_view;
    VkFramebuffer bright_framebuffer;

    // Blur ping-pong buffers (half resolution)
    VkImage blur_images[2];
    VkImageView blur_views[2];
    VkFramebuffer blur_framebuffers[2];

    // Pipelines
    VkPipeline threshold_pipeline;
    VkPipeline blur_pipeline;
    VkPipeline composite_pipeline;

    // Render pass for post-processing
    VkRenderPass postprocess_pass;
};
```

### 3.4 Simplified Bloom (Single-Pass Approximation)

For a quicker implementation, add bloom approximation directly in the main fragment shader:

```glsl
// In frag.glsl main(), before final output:

// Simple bloom approximation using emissive
vec3 bloomContrib = emissive * 0.3;  // Emissive contributes to bloom
float brightness = dot(color, vec3(0.2126, 0.7152, 0.0722));
if (brightness > 1.0) {
    bloomContrib += (color - vec3(1.0)) * 0.5;
}

// Fake bloom by slightly brightening and desaturating
float bloomLum = dot(bloomContrib, vec3(0.2126, 0.7152, 0.0722));
color += mix(bloomContrib, vec3(bloomLum), 0.3) * 0.4;
```

---

## Phase 4: Speed-Based Visual Effects

### 4.1 FOV Increase with Speed

```c
// In camera update
float base_fov = 60.0f;
float max_fov_boost = 20.0f;
float speed_factor = (current_speed - base_speed) / (max_speed - base_speed);
float current_fov = base_fov + max_fov_boost * smoothstep(0.0f, 1.0f, speed_factor);
```

### 4.2 Color Shift / Chromatic Aberration at High Speed

Add to fragment shader:
```glsl
// Chromatic aberration based on distance from center
vec2 center = vec2(0.5);
vec2 offset = (fragUV - center) * chromaticStrength * speedFactor;

vec3 color;
color.r = texture(sceneColor, fragUV + offset).r;
color.g = texture(sceneColor, fragUV).g;
color.b = texture(sceneColor, fragUV - offset).b;
```

### 4.3 Speed Lines (Instanced Quads)

```c
struct SpeedLine {
    float position[3];
    float velocity;
    float length;
    float alpha;
};

// Spawn speed lines at screen edges, moving toward center
// More lines and faster movement at higher speeds
void UpdateSpeedLines(struct EndlessRunnerState* state, float dt) {
    float spawn_rate = state->game_state.speed * 0.1f;
    // ... spawn and update logic
}
```

---

## Implementation Checklist

### Immediate (Use Existing Systems)
- [ ] Create procedural grid texture for floor tiles
- [ ] Define PBR material structs for all game objects
- [ ] Configure IBL environment (find/create cubemap)
- [ ] Set up lighting parameters in cartridge init
- [ ] Implement distance-based tile alpha fade

### Short-term (Minor Engine Additions)
- [ ] Add simplified bloom approximation to frag.glsl
- [ ] Implement FOV scaling based on speed
- [ ] Add speed-based emissive intensity multiplier

### Medium-term (New Systems)
- [ ] Full multi-pass bloom implementation
- [ ] Speed line particle system
- [ ] Chromatic aberration post-process
- [ ] Screen shake on near-miss/collision

### Polish
- [ ] Tune all color values and intensities
- [ ] Add smooth transitions between visual states
- [ ] Performance profiling and optimization

---

## Asset Requirements

### Textures to Create/Acquire
1. `floor_grid_basecolor.png` - Dark grid pattern (512x512)
2. `floor_grid_emissive.png` - Grid lines only, white on black
3. `floor_grid_normal.png` - Subtle beveled edges on grid
4. `synthwave_env.hdr` or KTX2 cubemap - Sunset gradient environment

### Models
- Player: Simple geometric shape (capsule, low-poly character)
- Obstacles: Cubes, cylinders, barriers (can use procedural geometry)
- Track edges: Extruded quads with beveled edges

---

## Performance Considerations

1. **Instance batching**: Group all floor tiles into single draw call
2. **Material sorting**: Minimize material switches (3-4 materials max)
3. **LOD for distant tiles**: Simpler geometry or skip normal mapping
4. **Bloom at half resolution**: Blur passes at 1/2 or 1/4 resolution
5. **Cull behind camera**: Don't render tiles that passed the player
