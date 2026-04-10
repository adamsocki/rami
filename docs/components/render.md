# Render Component

Attaches a 3D model (glTF) to an entity for rendering.

## Fields

| Field | Description |
|-------|-------------|
| Model | Path to the `.glb` or `.gltf` file. Browse via the asset dropdown. |
| Color | RGBA tint applied over the model's base material color. |
| Visible | Show or hide the mesh without removing the component. |
| Cast Shadows | Whether this mesh casts shadows onto other surfaces. |
| Receive Shadows | Whether this mesh receives shadows from other objects. |

## Model Loading

Models are loaded from the `assets/` folder relative to the project root. Use the **Asset Browser** to place models directly, or type the path into the Model field.

Supported formats: `.glb` (preferred), `.gltf`.

## Instanced Mesh Component

For rendering many identical objects efficiently, use the **Instanced Mesh** component instead. It supports a dynamic array of transforms with a single draw call per model.

## See Also

- [Asset Browser](../level_editor/asset_browser.md)
- [Light Component](light.md)
