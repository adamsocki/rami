# Light Component

Adds a light source to an entity.

## Light Types

| Type | Description |
|------|-------------|
| Directional | Infinite light source (like the sun). Direction is determined by the entity's rotation. |
| Point | Omnidirectional light that fades with distance. Position from entity's transform. |
| Spot | Cone-shaped light with inner and outer cone angles. Position and direction from transform. |

## Fields

| Field | Types | Description |
|-------|-------|-------------|
| Light Type | All | Directional, Point, or Spot |
| Color | All | RGB color of the light |
| Intensity | All | Brightness multiplier |
| Range | Point, Spot | Maximum distance the light reaches |
| Inner Cone Angle | Spot | Degrees — full-intensity cone |
| Outer Cone Angle | Spot | Degrees — falloff zone between inner and outer |
| Falloff | Point, Spot | Rate of intensity decay with distance |
| Cast Shadows | All | Enables shadow map for this light (higher GPU cost) |

## Tips

- Keep the number of shadow-casting lights low — each adds a shadow map render pass.
- Directional lights are best for outdoor scenes (sun/moon).
- Point lights work well for lamps, torches, and glowing objects.
- Spot lights are good for flashlights and stage lighting.

## See Also

- [Debug Panel — Visuals Tab](../level_editor/debug_panel.md) (toggle light gizmos)
- [Render Component](render.md)
