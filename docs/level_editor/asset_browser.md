# Asset Browser

The Asset Browser scans the project's `assets/` folder and lists all usable files.

## Asset Types

| Type | Extensions |
|------|-----------|
| Model | `.glb`, `.gltf` |
| Texture | `.png`, `.jpg`, `.jpeg`, `.bmp` |
| Audio | `.wav`, `.ogg` |
| Level | `.json` (level files) |

## Browsing

- Use the **search bar** to filter by filename.
- Use the **Type** dropdown to show only one category of asset.
- Click **Refresh** to re-scan the assets folder after adding files on disk.

## Placing a Model

1. Filter or scroll to find a model asset.
2. Select it (single click).
3. Click **Place** — the editor enters placement mode.
4. Click in the viewport to drop a new entity with a Render component at the cursor position.
5. Press `Escape` to cancel placement mode.

## See Also

- [Render Component](../components/render.md)
- [Entity List](entity_list.md)
