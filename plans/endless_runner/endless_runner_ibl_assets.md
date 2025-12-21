# Endless Runner IBL/HDRI Asset Guide

## Overview

This guide covers sourcing and processing IBL (Image-Based Lighting) assets for the endless runner's synthwave aesthetic.

---

## Recommended Free HDRI Sources

### Primary Sources (CC0 License)

| Source | URL | Notes |
|--------|-----|-------|
| **Poly Haven** | [polyhaven.com/hdris](https://polyhaven.com/hdris) | Best quality, no login, CC0 |
| **HDRI Skies** | [hdri-skies.com/free-hdris](https://hdri-skies.com/free-hdris) | Sky-focused, 2K free |
| **HDRMAPS** | [hdrmaps.com/freebies](https://hdrmaps.com/freebies) | High quality freebies |
| **HDRI Hub** | [hdri-hub.com/free-hdri-environments](https://www.hdri-hub.com/free-hdri-environments-for-download) | Good variety |

### Recommended Poly Haven HDRIs for Synthwave

These sunset HDRIs work well as a base for the synthwave look:

1. **[Belfast Sunset (Pure Sky)](https://polyhaven.com/a/belfast_sunset_puresky)**
   - Sky-only (no ground clutter)
   - Warm golden/violet gradient
   - 24K available, CC0

2. **[Industrial Sunset (Pure Sky)](https://polyhaven.com/a/industrial_sunset_puresky)**
   - Clean sky-only version
   - Good color range
   - 273K+ downloads

3. **[Venice Sunset](https://polyhaven.com/a/venice_sunset)**
   - Clear sky, strong horizon glow
   - Great for chrome reflections

4. **[Sunset Fairway](https://polyhaven.com/a/sunset_fairway)**
   - Medium contrast
   - Good for balanced lighting

### Download Settings

When downloading from Poly Haven:
- **Resolution**: 2K or 4K (2K is sufficient for game use)
- **Format**: HDR or EXR
- **Tone Mapping**: None (raw HDR data)

---

## Processing HDRIs for Rami Engine

### Prerequisites

1. **Filament cmgen tool**
   - Download from [Filament releases](https://github.com/google/filament/releases)
   - Extract and locate `cmgen` binary in `/bin/` folder
   - Add to PATH or set `CMGEN` environment variable

2. **HDR source file**
   - Equirectangular format (2:1 aspect ratio)
   - HDR or EXR format preferred
   - Recommended: 2048x1024 or 4096x2048 pixels

### Using the Build Script

The engine includes a build script at [tools/build_ibl.sh](../../tools/build_ibl.sh):

```bash
# Basic usage
./tools/build_ibl.sh path/to/sunset.hdr assets/env/synthwave

# With custom size (default 256)
IBL_SIZE=512 ./tools/build_ibl.sh path/to/sunset.hdr assets/env/synthwave

# Output structure:
# assets/env/synthwave/
#   ├── prefiltered.ktx    # Specular IBL cubemap (mipmapped)
#   ├── irradiance.ktx     # Diffuse irradiance cubemap
#   └── brdf_lut.ktx       # BRDF lookup table
```

### Manual cmgen Usage

For more control:

```bash
# Generate IBL with specific parameters
cmgen --format=ktx \
      --size=256 \
      --ibl-samples=1024 \
      --deploy=./output_dir \
      --ibl-dfg=./output_dir/brdf_lut.ktx \
      input_sunset.hdr

# Rename outputs for engine compatibility
mv output_dir/input_sunset_ibl.ktx output_dir/prefiltered.ktx
cp output_dir/prefiltered.ktx output_dir/irradiance.ktx
```

### Key cmgen Options

| Option | Description | Recommended |
|--------|-------------|-------------|
| `--size` | Cubemap face size | 256 (game), 512 (quality) |
| `--ibl-samples` | Quality samples | 1024 |
| `--format` | Output format | ktx |
| `--ibl-dfg` | Generate BRDF LUT | Required |

---

## Creating Custom Synthwave Gradient HDRI

Since authentic synthwave HDRIs are rare, here's how to create one:

### Option 1: Edit Existing HDRI (Recommended)

Use image editing software (Photoshop, GIMP, Krita with OpenColorIO):

1. Open a sunset HDRI in HDR-capable software
2. Apply color grading:
   - Shift blues → deep purple
   - Shift oranges → hot pink/magenta
   - Boost saturation on horizon
3. Add gradient overlay if needed
4. Export as HDR/EXR

### Option 2: Procedural Generation

Create a simple gradient HDRI programmatically:

```python
# Python script to generate synthwave gradient HDRI
import numpy as np
import imageio

def generate_synthwave_hdri(width=2048, height=1024):
    # Create coordinate grid
    y = np.linspace(1, 0, height)[:, np.newaxis]
    x = np.linspace(0, 1, width)[np.newaxis, :]

    # Sky gradient (top purple -> bottom orange)
    sky_top = np.array([0.1, 0.02, 0.3])      # Deep purple
    sky_mid = np.array([0.5, 0.05, 0.4])      # Magenta
    horizon = np.array([2.0, 0.4, 0.1])       # HDR orange (bright)

    # Blend based on vertical position
    color = np.zeros((height, width, 3))

    # Upper sky (top 60%)
    mask_upper = y > 0.4
    t_upper = (y - 0.4) / 0.6
    color += mask_upper * (sky_top * t_upper + sky_mid * (1 - t_upper))[:, :, np.newaxis].T

    # Lower sky + horizon (bottom 40%)
    mask_lower = y <= 0.4
    t_lower = y / 0.4
    color += mask_lower * (sky_mid * t_lower + horizon * (1 - t_lower))[:, :, np.newaxis].T

    # Add sun glow near horizon center
    sun_x, sun_y = 0.5, 0.3
    dist = np.sqrt((x - sun_x)**2 + ((y - sun_y) * 2)**2)
    sun_glow = np.exp(-dist * 5) * 3.0  # HDR glow
    sun_color = np.array([3.0, 1.0, 0.5])
    color += sun_glow[:, :, np.newaxis] * sun_color

    return color.astype(np.float32)

# Generate and save
hdri = generate_synthwave_hdri()
imageio.imwrite('synthwave_gradient.hdr', hdri, format='HDR-FI')
```

### Option 3: Use Blender

1. Create new scene in Blender
2. World → Surface → Background → Use Nodes
3. Add Gradient Texture (Spherical)
4. Use ColorRamp to create synthwave colors
5. Render to equirectangular HDR

---

## Loading IBL in Endless Runner

### In Cartridge Init

```c
void EndlessRunnerInit(void) {
    // ... other init code ...

    // Load synthwave IBL environment
    SetEnvironmentPrefilteredFromDirectory("assets/env/synthwave");

    // Configure IBL parameters for synthwave look
    g_light_system.ibl_intensity = 0.8f;
    g_light_system.ibl_diffuse_scale = 0.3f;   // Subtle ambient
    g_light_system.ibl_specular_scale = 1.2f;  // Strong reflections
    g_light_system.emissive_multiplier = 1.5f; // Boost glow
    g_light_system.dirty = 1;
}
```

---

## Quick Start Checklist

1. [ ] Download [Belfast Sunset Pure Sky](https://polyhaven.com/a/belfast_sunset_puresky) (2K HDR)
2. [ ] Install Filament cmgen tool
3. [ ] Run: `./tools/build_ibl.sh belfast_sunset_puresky_2k.hdr assets/env/synthwave`
4. [ ] (Optional) Color grade the HDR for more synthwave purple/pink tones
5. [ ] Call `SetEnvironmentPrefilteredFromDirectory("assets/env/synthwave")` in cartridge init
6. [ ] Configure IBL parameters for desired look

---

## Asset Directory Structure

```
assets/
└── env/
    └── synthwave/
        ├── prefiltered.ktx   # Specular IBL (from cmgen)
        ├── irradiance.ktx    # Diffuse IBL (from cmgen)
        └── brdf_lut.ktx      # BRDF LUT (from cmgen)
```

---

## Troubleshooting

### "cmgen not found"
- Set `CMGEN=/path/to/cmgen` before running build script
- Or add Filament bin directory to PATH

### Dark/missing reflections
- Ensure all three KTX files are present
- Check file paths in `SetEnvironmentPrefilteredFromDirectory`
- Verify IBL intensity > 0

### Wrong colors
- Ensure HDR source is not tonemapped
- Check that format is HDR or EXR, not JPEG/PNG

### Blocky cubemap
- Increase `IBL_SIZE` to 512 or higher
- Use higher resolution source HDRI
